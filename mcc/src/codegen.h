#ifndef CODEGEN_H
#define CODEGEN_H

#include <stdio.h>

#include "ast.h"

/* Генерирует ассемблерный код NASM (x86-64, Linux) для программы. */
void codegen(FILE *out, Node *root, int nslots);

#endif
