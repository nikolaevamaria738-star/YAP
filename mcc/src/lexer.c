/* Лексический анализатор: превращает текст программы в поток токенов. */
#include "lexer.h"

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

void lexer_init(Lexer *l, const char *src) {
    l->src = src;
    l->pos = 0;
    l->line = 1;
    l->col = 1;
}

static int cur(Lexer *l) { return (unsigned char)l->src[l->pos]; }
static int nxt(Lexer *l) {
    return l->src[l->pos] ? (unsigned char)l->src[l->pos + 1] : 0;
}
static void adv(Lexer *l) {
    if (cur(l) == '\n') {
        l->line++;
        l->col = 1;
    } else {
        l->col++;
    }
    l->pos++;
}

static void skip_space_and_comments(Lexer *l) {
    for (;;) {
        int c = cur(l);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            adv(l);
        } else if (c == '/' && nxt(l) == '/') {
            while (cur(l) && cur(l) != '\n') adv(l);
        } else if (c == '/' && nxt(l) == '*') {
            int sl = l->line, sc = l->col;
            adv(l);
            adv(l);
            while (cur(l) && !(cur(l) == '*' && nxt(l) == '/')) adv(l);
            if (!cur(l)) fatal_at(sl, sc, "незакрытый комментарий");
            adv(l);
            adv(l);
        } else {
            break;
        }
    }
}

static const struct { const char *word; TokenKind kind; } keywords[] = {
    {"int", T_INT}, {"if", T_IF}, {"else", T_ELSE},
    {"while", T_WHILE}, {"print", T_PRINT},
};

const char *token_name(TokenKind k) {
    switch (k) {
    case T_EOF: return "конец файла";
    case T_NUM: return "число";
    case T_IDENT: return "идентификатор";
    case T_INT: return "'int'";
    case T_IF: return "'if'";
    case T_ELSE: return "'else'";
    case T_WHILE: return "'while'";
    case T_PRINT: return "'print'";
    case T_LPAREN: return "'('";
    case T_RPAREN: return "')'";
    case T_LBRACE: return "'{'";
    case T_RBRACE: return "'}'";
    case T_SEMI: return "';'";
    case T_ASSIGN: return "'='";
    case T_PLUS: return "'+'";
    case T_MINUS: return "'-'";
    case T_STAR: return "'*'";
    case T_SLASH: return "'/'";
    case T_PERCENT: return "'%'";
    case T_EQ: return "'=='";
    case T_NE: return "'!='";
    case T_LT: return "'<'";
    case T_LE: return "'<='";
    case T_GT: return "'>'";
    case T_GE: return "'>='";
    case T_AND: return "'&&'";
    case T_OR: return "'||'";
    case T_NOT: return "'!'";
    }
    return "?";
}

Token lexer_next(Lexer *l) {
    skip_space_and_comments(l);

    Token t = {0};
    t.line = l->line;
    t.col = l->col;
    int c = cur(l);

    if (!c) {
        t.kind = T_EOF;
        return t;
    }

    /* число */
    if (isdigit(c)) {
        size_t start = l->pos;
        while (isdigit(cur(l))) adv(l);
        if (isalpha(cur(l)) || cur(l) == '_')
            fatal_at(l->line, l->col, "неверный числовой литерал");
        char *s = xstrndup(l->src + start, l->pos - start);
        errno = 0;
        unsigned long long v = strtoull(s, NULL, 10);
        if (errno == ERANGE || v > (unsigned long long)LLONG_MAX)
            fatal_at(t.line, t.col, "целочисленный литерал слишком велик");
        free(s);
        t.kind = T_NUM;
        t.num = (long long)v;
        return t;
    }

    /* идентификатор или ключевое слово */
    if (isalpha(c) || c == '_') {
        size_t start = l->pos;
        while (isalnum(cur(l)) || cur(l) == '_') adv(l);
        char *s = xstrndup(l->src + start, l->pos - start);
        for (size_t i = 0; i < sizeof keywords / sizeof keywords[0]; i++) {
            if (strcmp(s, keywords[i].word) == 0) {
                t.kind = keywords[i].kind;
                free(s);
                return t;
            }
        }
        t.kind = T_IDENT;
        t.text = s;
        return t;
    }

    /* операторы и пунктуация */
    int n = nxt(l);
    adv(l);
    switch (c) {
    case '(': t.kind = T_LPAREN; return t;
    case ')': t.kind = T_RPAREN; return t;
    case '{': t.kind = T_LBRACE; return t;
    case '}': t.kind = T_RBRACE; return t;
    case ';': t.kind = T_SEMI; return t;
    case '+': t.kind = T_PLUS; return t;
    case '-': t.kind = T_MINUS; return t;
    case '*': t.kind = T_STAR; return t;
    case '/': t.kind = T_SLASH; return t;
    case '%': t.kind = T_PERCENT; return t;
    case '=':
        if (n == '=') { adv(l); t.kind = T_EQ; } else t.kind = T_ASSIGN;
        return t;
    case '!':
        if (n == '=') { adv(l); t.kind = T_NE; } else t.kind = T_NOT;
        return t;
    case '<':
        if (n == '=') { adv(l); t.kind = T_LE; } else t.kind = T_LT;
        return t;
    case '>':
        if (n == '=') { adv(l); t.kind = T_GE; } else t.kind = T_GT;
        return t;
    case '&':
        if (n == '&') { adv(l); t.kind = T_AND; return t; }
        break;
    case '|':
        if (n == '|') { adv(l); t.kind = T_OR; return t; }
        break;
    }
    if (isprint(c))
        fatal_at(t.line, t.col, "неожиданный символ '%c'", c);
    fatal_at(t.line, t.col, "неожиданный символ с кодом 0x%02X", c);
}
