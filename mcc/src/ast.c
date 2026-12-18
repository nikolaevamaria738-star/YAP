#include "ast.h"

#include "common.h"

Node *node_new(NodeKind kind, int line, int col) {
    Node *n = xmalloc(sizeof *n);
    n->kind = kind;
    n->line = line;
    n->col = col;
    return n;
}

void block_add(Node *block, Node *stmt) {
    if (block->count == block->cap) {
        block->cap = block->cap ? block->cap * 2 : 8;
        block->list = xrealloc(block->list, block->cap * sizeof *block->list);
    }
    block->list[block->count++] = stmt;
}
