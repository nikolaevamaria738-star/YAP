#ifndef LEXER_H
#define LEXER_H

#include <stddef.h>

typedef enum {
    T_EOF, T_NUM, T_IDENT,
    /* ключевые слова */
    T_INT, T_IF, T_ELSE, T_WHILE, T_PRINT,
    /* пунктуация */
    T_LPAREN, T_RPAREN, T_LBRACE, T_RBRACE, T_SEMI, T_ASSIGN,
    /* арифметика */
    T_PLUS, T_MINUS, T_STAR, T_SLASH, T_PERCENT,
    /* сравнения */
    T_EQ, T_NE, T_LT, T_LE, T_GT, T_GE,
    /* логика */
    T_AND, T_OR, T_NOT
} TokenKind;

typedef struct {
    TokenKind kind;
    int line, col;
    char *text;       /* только для T_IDENT */
    long long num;    /* только для T_NUM */
} Token;

typedef struct {
    const char *src;
    size_t pos;
    int line, col;
} Lexer;

void lexer_init(Lexer *l, const char *src);
Token lexer_next(Lexer *l);
const char *token_name(TokenKind k);

#endif
