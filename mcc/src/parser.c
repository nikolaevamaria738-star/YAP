/* Рекурсивный нисходящий синтаксический анализатор.
 *
 * Грамматика (EBNF):
 *   program  = { stmt } ;
 *   stmt     = "int" IDENT [ "=" expr ] ";"
 *            | IDENT "=" expr ";"
 *            | "print" "(" expr ")" ";"
 *            | "if" "(" expr ")" stmt [ "else" stmt ]
 *            | "while" "(" expr ")" stmt
 *            | "{" { stmt } "}" ;
 *   expr     = or ;
 *   or       = and { "||" and } ;
 *   and      = equality { "&&" equality } ;
 *   equality = relation { ("==" | "!=") relation } ;
 *   relation = additive { ("<" | "<=" | ">" | ">=") additive } ;
 *   additive = term { ("+" | "-") term } ;
 *   term     = unary { ("*" | "/" | "%") unary } ;
 *   unary    = ("-" | "!") unary | primary ;
 *   primary  = NUMBER | IDENT | "(" expr ")" ;
 */
#include "parser.h"

#include "common.h"
#include "lexer.h"

typedef struct {
    Lexer lx;
    Token cur;
} Parser;

static void next(Parser *p) { p->cur = lexer_next(&p->lx); }

static Token expect(Parser *p, TokenKind k) {
    if (p->cur.kind != k)
        fatal_at(p->cur.line, p->cur.col, "ожидалось %s, найдено %s",
                 token_name(k), token_name(p->cur.kind));
    Token t = p->cur;
    next(p);
    return t;
}

static Node *parse_expr(Parser *p);
static Node *parse_stmt(Parser *p, int allow_decl);

/* ---------- выражения ---------- */

static Node *parse_primary(Parser *p) {
    Token t = p->cur;
    if (t.kind == T_NUM) {
        next(p);
        Node *n = node_new(N_NUM, t.line, t.col);
        n->num = t.num;
        return n;
    }
    if (t.kind == T_IDENT) {
        next(p);
        Node *n = node_new(N_VAR, t.line, t.col);
        n->name = t.text;
        return n;
    }
    if (t.kind == T_LPAREN) {
        next(p);
        Node *e = parse_expr(p);
        expect(p, T_RPAREN);
        return e;
    }
    fatal_at(t.line, t.col, "ожидалось выражение, найдено %s",
             token_name(t.kind));
}

static Node *parse_unary(Parser *p) {
    Token t = p->cur;
    if (t.kind == T_MINUS || t.kind == T_NOT) {
        next(p);
        Node *n = node_new(N_UNARY, t.line, t.col);
        n->op = t.kind;
        n->a = parse_unary(p);
        return n;
    }
    return parse_primary(p);
}

/* Уровни приоритета бинарных операций (от низкого к высокому). */
#define LAST_LEVEL 5

static int in_level(int lv, TokenKind k) {
    switch (lv) {
    case 0: return k == T_OR;
    case 1: return k == T_AND;
    case 2: return k == T_EQ || k == T_NE;
    case 3: return k == T_LT || k == T_LE || k == T_GT || k == T_GE;
    case 4: return k == T_PLUS || k == T_MINUS;
    case 5: return k == T_STAR || k == T_SLASH || k == T_PERCENT;
    }
    return 0;
}

static Node *parse_level(Parser *p, int lv) {
    if (lv > LAST_LEVEL) return parse_unary(p);
    Node *left = parse_level(p, lv + 1);
    while (in_level(lv, p->cur.kind)) {
        Token op = p->cur;
        next(p);
        Node *right = parse_level(p, lv + 1);
        Node *n = node_new(N_BINARY, op.line, op.col);
        n->op = op.kind;
        n->a = left;
        n->b = right;
        left = n;
    }
    return left;
}

static Node *parse_expr(Parser *p) { return parse_level(p, 0); }

/* ---------- операторы ---------- */

static Node *parse_stmt(Parser *p, int allow_decl) {
    Token t = p->cur;
    switch (t.kind) {
    case T_INT: {
        if (!allow_decl)
            fatal_at(t.line, t.col,
                     "объявление переменной здесь недопустимо; "
                     "заключите его в блок { }");
        next(p);
        Token id = expect(p, T_IDENT);
        Node *n = node_new(N_DECL, id.line, id.col);
        n->name = id.text;
        if (p->cur.kind == T_ASSIGN) {
            next(p);
            n->a = parse_expr(p);
        }
        expect(p, T_SEMI);
        return n;
    }
    case T_IDENT: {
        next(p);
        Node *n = node_new(N_ASSIGN, t.line, t.col);
        n->name = t.text;
        expect(p, T_ASSIGN);
        n->a = parse_expr(p);
        expect(p, T_SEMI);
        return n;
    }
    case T_PRINT: {
        next(p);
        Node *n = node_new(N_PRINT, t.line, t.col);
        expect(p, T_LPAREN);
        n->a = parse_expr(p);
        expect(p, T_RPAREN);
        expect(p, T_SEMI);
        return n;
    }
    case T_IF: {
        next(p);
        Node *n = node_new(N_IF, t.line, t.col);
        expect(p, T_LPAREN);
        n->a = parse_expr(p);
        expect(p, T_RPAREN);
        n->b = parse_stmt(p, 0);
        if (p->cur.kind == T_ELSE) {
            next(p);
            n->c = parse_stmt(p, 0);
        }
        return n;
    }
    case T_WHILE: {
        next(p);
        Node *n = node_new(N_WHILE, t.line, t.col);
        expect(p, T_LPAREN);
        n->a = parse_expr(p);
        expect(p, T_RPAREN);
        n->b = parse_stmt(p, 0);
        return n;
    }
    case T_LBRACE: {
        next(p);
        Node *n = node_new(N_BLOCK, t.line, t.col);
        while (p->cur.kind != T_RBRACE && p->cur.kind != T_EOF)
            block_add(n, parse_stmt(p, 1));
        expect(p, T_RBRACE);
        return n;
    }
    default:
        fatal_at(t.line, t.col, "ожидался оператор, найдено %s",
                 token_name(t.kind));
    }
}

Node *parse_program(const char *src) {
    Parser p;
    lexer_init(&p.lx, src);
    next(&p);
    Node *root = node_new(N_BLOCK, 1, 1);
    while (p.cur.kind != T_EOF) block_add(root, parse_stmt(&p, 1));
    return root;
}
