#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

/* Имя компилируемого файла (для сообщений об ошибках). */
extern const char *g_filename;

void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
char *xstrndup(const char *s, size_t n);

/* Сообщение об ошибке в формате файл:строка:столбец и завершение с кодом 1. */
void fatal_at(int line, int col, const char *fmt, ...)
    __attribute__((noreturn, format(printf, 3, 4)));

#endif
