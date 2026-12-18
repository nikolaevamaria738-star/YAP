#ifndef PARSER_H
#define PARSER_H

#include "ast.h"

/* Разбирает программу и возвращает корневой блок AST. */
Node *parse_program(const char *src);

#endif
