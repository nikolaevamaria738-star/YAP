/* Семантический анализ: таблица символов с вложенными областями видимости. */
#include "sema.h"

#include <string.h>

#include "common.h"

typedef struct {
    const char *name;
    int slot;
    int depth;
} Sym;

static Sym *syms;
static int nsyms, cap_syms;
static int depth;
static int nslots;

static Sym *lookup(const char *name, int only_current_scope) {
    for (int i = nsyms - 1; i >= 0; i--) {
        if (only_current_scope && syms[i].depth != depth) break;
        if (strcmp(syms[i].name, name) == 0) return &syms[i];
    }
    return NULL;
}

static void declare(Node *n) {
    if (lookup(n->name, 1))
        fatal_at(n->line, n->col,
                 "переменная '%s' уже объявлена в этой области видимости",
                 n->name);
    if (nsyms == cap_syms) {
        cap_syms = cap_syms ? cap_syms * 2 : 16;
        syms = xrealloc(syms, cap_syms * sizeof *syms);
    }
    n->slot = nslots++;
    syms[nsyms++] = (Sym){n->name, n->slot, depth};
}

static void walk(Node *n) {
    if (!n) return;
    switch (n->kind) {
    case N_NUM:
        break;
    case N_VAR:
    case N_ASSIGN: {
        Sym *s = lookup(n->name, 0);
        if (!s)
            fatal_at(n->line, n->col, "переменная '%s' не объявлена", n->name);
        n->slot = s->slot;
        walk(n->a);
        break;
    }
    case N_UNARY:
    case N_PRINT:
        walk(n->a);
        break;
    case N_BINARY:
        walk(n->a);
        walk(n->b);
        break;
    case N_DECL:
        /* инициализатор вычисляется до появления имени в области видимости */
        walk(n->a);
        declare(n);
        break;
    case N_IF:
        walk(n->a);
        walk(n->b);
        walk(n->c);
        break;
    case N_WHILE:
        walk(n->a);
        walk(n->b);
        break;
    case N_BLOCK:
        depth++;
        for (int i = 0; i < n->count; i++) walk(n->list[i]);
        while (nsyms > 0 && syms[nsyms - 1].depth == depth) nsyms--;
        depth--;
        break;
    }
}

int sema_check(Node *root) {
    depth = 0;
    nsyms = 0;
    nslots = 0;
    walk(root);
    return nslots;
}
