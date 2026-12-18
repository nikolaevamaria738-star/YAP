#ifndef AST_H
#define AST_H

#include "lexer.h"

typedef enum {
    /* выражения */
    N_NUM, N_VAR, N_UNARY, N_BINARY,
    /* операторы */
    N_DECL, N_ASSIGN, N_PRINT, N_IF, N_WHILE, N_BLOCK
} NodeKind;

typedef struct Node Node;
struct Node {
    NodeKind kind;
    int line, col;
    long long num;   /* N_NUM */
    char *name;      /* N_VAR, N_DECL, N_ASSIGN */
    TokenKind op;    /* N_UNARY, N_BINARY */
    int slot;        /* номер ячейки переменной в кадре (заполняет sema) */
    /* N_UNARY: a;  N_BINARY: a, b;  N_DECL/N_ASSIGN/N_PRINT: a (выражение);
       N_IF: a=условие, b=then, c=else;  N_WHILE: a=условие, b=тело */
    Node *a, *b, *c;
    Node **list;     /* N_BLOCK: операторы */
    int count, cap;
};

Node *node_new(NodeKind kind, int line, int col);
void block_add(Node *block, Node *stmt);

#endif
