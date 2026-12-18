/* mcc - компилятор учебного языка MiniC в ассемблер NASM (x86-64, Linux). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"
#include "codegen.h"
#include "common.h"
#include "parser.h"
#include "sema.h"

static void usage(void) {
    fprintf(stderr, "Использование: mcc [-o выход.asm] исходник.mc\n");
}

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "mcc: не удалось открыть '%s'\n", path);
        exit(2);
    }
    size_t len = 0, cap = 4096;
    char *buf = xmalloc(cap);
    size_t n;
    while ((n = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += n;
        if (len + 1 >= cap) {
            cap *= 2;
            buf = xrealloc(buf, cap);
        }
    }
    buf[len] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char **argv) {
    const char *input = NULL, *output = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            output = argv[++i];
        } else if (argv[i][0] == '-' && argv[i][1]) {
            usage();
            return 2;
        } else if (!input) {
            input = argv[i];
        } else {
            usage();
            return 2;
        }
    }
    if (!input) {
        usage();
        return 2;
    }

    g_filename = input;
    char *src = read_file(input);

    Node *ast = parse_program(src);   /* лексика + синтаксис */
    int nslots = sema_check(ast);     /* семантика */

    FILE *out = stdout;
    if (output) {
        out = fopen(output, "w");
        if (!out) {
            fprintf(stderr, "mcc: не удалось создать '%s'\n", output);
            return 2;
        }
    }
    codegen(out, ast, nslots);        /* генерация кода */
    if (out != stdout) fclose(out);
    return 0;
}
