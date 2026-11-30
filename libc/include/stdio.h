/* The console I/O of the C library (docs/libc.md § I/O). */
#ifndef _STDIO_H
#define _STDIO_H

#define EOF (-1)

#ifndef __B8_SIZE_T
#define __B8_SIZE_T
typedef unsigned int size_t;
#endif

/* stdarg.h's va_list, which stdio.h may not define under that name (C99 §7.19.1p1). */
typedef char *__b8_va_list;

int putchar(int c);
int getchar(void);
int puts(const char *s);
int printf(const char *format, ...);
int vprintf(const char *format, __b8_va_list arg);
int sprintf(char *s, const char *format, ...);
int vsprintf(char *s, const char *format, __b8_va_list arg);
int snprintf(char *s, size_t n, const char *format, ...);
int vsnprintf(char *s, size_t n, const char *format, __b8_va_list arg);

#endif
