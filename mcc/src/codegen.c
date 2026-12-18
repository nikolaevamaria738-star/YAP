/* Генератор кода: обход AST и вывод ассемблера NASM для x86-64 Linux.
 *
 * Модель вычислений: результат любого выражения оказывается в rax.
 * Для бинарных операций левый операнд временно кладётся в стек.
 * Переменные хранятся в кадре: [rbp - 8*(slot+1)].
 * Вывод и завершение выполняются прямыми системными вызовами (без libc).
 */
#include "codegen.h"

#include <stdarg.h>

#include "common.h"

static FILE *out;
static int label_counter;

static void emit(const char *fmt, ...) {
    va_list ap;
    fputs("    ", out);
    va_start(ap, fmt);
    vfprintf(out, fmt, ap);
    va_end(ap);
    fputc('\n', out);
}

static int new_label(void) { return label_counter++; }
static void emit_label(int id) { fprintf(out, "L%d:\n", id); }

static int var_offset(const Node *n) { return 8 * (n->slot + 1); }

static void gen_expr(Node *n);

static const char *setcc_name(TokenKind op) {
    switch (op) {
    case T_EQ: return "sete";
    case T_NE: return "setne";
    case T_LT: return "setl";
    case T_LE: return "setle";
    case T_GT: return "setg";
    case T_GE: return "setge";
    default: return NULL;
    }
}

/* Деление и остаток со знаком. Особые случаи: делитель 0 (ошибка времени
 * выполнения) и INT64_MIN / -1 (аппаратное переполнение). */
static void gen_div(int want_remainder) {
    int normal = new_label(), done = new_label();
    emit("test rcx, rcx");
    emit("jz div_zero");
    emit("cmp rcx, -1");
    emit("jne L%d", normal);
    if (want_remainder)
        emit("xor eax, eax");
    else
        emit("neg rax");
    emit("jmp L%d", done);
    emit_label(normal);
    emit("cqo");
    emit("idiv rcx");
    if (want_remainder) emit("mov rax, rdx");
    emit_label(done);
}

static void gen_logical(Node *n) {
    int is_and = (n->op == T_AND);
    int short_circuit = new_label(), done = new_label();
    gen_expr(n->a);
    emit("test rax, rax");
    emit("%s L%d", is_and ? "jz" : "jnz", short_circuit);
    gen_expr(n->b);
    emit("test rax, rax");
    emit("%s L%d", is_and ? "jz" : "jnz", short_circuit);
    emit("mov eax, %d", is_and ? 1 : 0);
    emit("jmp L%d", done);
    emit_label(short_circuit);
    emit("mov eax, %d", is_and ? 0 : 1);
    emit_label(done);
}

static void gen_expr(Node *n) {
    switch (n->kind) {
    case N_NUM:
        emit("mov rax, %lld", n->num);
        break;
    case N_VAR:
        emit("mov rax, [rbp - %d]", var_offset(n));
        break;
    case N_UNARY:
        gen_expr(n->a);
        if (n->op == T_MINUS) {
            emit("neg rax");
        } else { /* T_NOT */
            emit("test rax, rax");
            emit("sete al");
            emit("movzx eax, al");
        }
        break;
    case N_BINARY:
        if (n->op == T_AND || n->op == T_OR) {
            gen_logical(n);
            break;
        }
        gen_expr(n->a);
        emit("push rax");
        gen_expr(n->b);
        emit("mov rcx, rax");
        emit("pop rax");
        switch (n->op) {
        case T_PLUS: emit("add rax, rcx"); break;
        case T_MINUS: emit("sub rax, rcx"); break;
        case T_STAR: emit("imul rax, rcx"); break;
        case T_SLASH: gen_div(0); break;
        case T_PERCENT: gen_div(1); break;
        default:
            emit("cmp rax, rcx");
            emit("%s al", setcc_name(n->op));
            emit("movzx eax, al");
            break;
        }
        break;
    default:
        break;
    }
}

static void gen_stmt(Node *n) {
    switch (n->kind) {
    case N_DECL:
    case N_ASSIGN:
        fprintf(out, "    ; строка %d\n", n->line);
        if (n->a)
            gen_expr(n->a);
        else
            emit("xor eax, eax");
        emit("mov [rbp - %d], rax", var_offset(n));
        break;
    case N_PRINT:
        fprintf(out, "    ; строка %d: print\n", n->line);
        gen_expr(n->a);
        emit("call print_int");
        break;
    case N_IF: {
        int l_else = new_label(), l_end = new_label();
        fprintf(out, "    ; строка %d: if\n", n->line);
        gen_expr(n->a);
        emit("test rax, rax");
        emit("jz L%d", l_else);
        gen_stmt(n->b);
        if (n->c) emit("jmp L%d", l_end);
        emit_label(l_else);
        if (n->c) {
            gen_stmt(n->c);
            emit_label(l_end);
        }
        break;
    }
    case N_WHILE: {
        int l_begin = new_label(), l_end = new_label();
        fprintf(out, "    ; строка %d: while\n", n->line);
        emit_label(l_begin);
        gen_expr(n->a);
        emit("test rax, rax");
        emit("jz L%d", l_end);
        gen_stmt(n->b);
        emit("jmp L%d", l_begin);
        emit_label(l_end);
        break;
    }
    case N_BLOCK:
        for (int i = 0; i < n->count; i++) gen_stmt(n->list[i]);
        break;
    default:
        break;
    }
}

static const char runtime[] =
    "\n"
    "; ---- подпрограмма: вывести знаковое число из rax и перевод строки ----\n"
    "print_int:\n"
    "    push rbp\n"
    "    mov rbp, rsp\n"
    "    sub rsp, 32\n"
    "    mov r8, rax            ; запомнить знак\n"
    "    test rax, rax\n"
    "    jns .abs\n"
    "    neg rax                ; для INT64_MIN даёт то же значение, ниже\n"
    "                           ; оно трактуется как беззнаковое - верно\n"
    ".abs:\n"
    "    mov rsi, rbp           ; буфер заполняется с конца\n"
    "    dec rsi\n"
    "    mov byte [rsi], 10\n"
    "    mov rcx, 10\n"
    ".digit:\n"
    "    xor edx, edx\n"
    "    div rcx                ; беззнаковое деление rdx:rax на 10\n"
    "    add dl, '0'\n"
    "    dec rsi\n"
    "    mov [rsi], dl\n"
    "    test rax, rax\n"
    "    jnz .digit\n"
    "    test r8, r8\n"
    "    jns .write\n"
    "    dec rsi\n"
    "    mov byte [rsi], '-'\n"
    ".write:\n"
    "    mov rdx, rbp\n"
    "    sub rdx, rsi           ; длина строки\n"
    "    mov edi, 1             ; stdout\n"
    "    mov eax, 1             ; sys_write\n"
    "    syscall\n"
    "    leave\n"
    "    ret\n"
    "\n"
    "; ---- ошибка времени выполнения: деление на ноль ----\n"
    "div_zero:\n"
    "    mov eax, 1             ; sys_write\n"
    "    mov edi, 2             ; stderr\n"
    "    lea rsi, [rel msg_divzero]\n"
    "    mov edx, msg_divzero_len\n"
    "    syscall\n"
    "    mov eax, 60            ; sys_exit\n"
    "    mov edi, 1\n"
    "    syscall\n"
    "\n"
    "section .rodata\n"
    "msg_divzero: db \"Ошибка выполнения: деление на ноль\", 10\n"
    "msg_divzero_len equ $ - msg_divzero\n"
    "\n"
    "section .note.GNU-stack noalloc noexec nowrite progbits\n";

void codegen(FILE *f, Node *root, int nslots) {
    out = f;
    label_counter = 0;
    int frame = ((nslots * 8) + 15) & ~15; /* выравнивание кадра по 16 байт */

    fprintf(out, "; Сгенерировано компилятором mcc (NASM, x86-64, Linux)\n");
    fprintf(out, "; Сборка: nasm -f elf64 prog.asm -o prog.o && ld prog.o -o prog\n");
    fprintf(out, "bits 64\n");
    fprintf(out, "default rel\n\n");
    fprintf(out, "section .text\n");
    fprintf(out, "global _start\n\n");
    fprintf(out, "_start:\n");
    emit("mov rbp, rsp");
    if (frame > 0) emit("sub rsp, %d", frame);
    fputc('\n', out);

    gen_stmt(root);

    fprintf(out, "\n    ; выход с кодом 0\n");
    emit("mov eax, 60");
    emit("xor edi, edi");
    emit("syscall");
    fputs(runtime, out);
}
