/* The general utilities (C99 §7.20, docs/libc.md). Each function is its own member of libc.b8a;
   exit and _Exit end the program through the _exit stub and abort through _abort, and malloc grows
   the heap through _sbrk (sys/b8stubs.h). There is no environment and no command processor. A
   multibyte character is the "C" locale's UTF-8 of at most MB_CUR_MAX bytes, a wide character one
   wchar_t of the Basic Multilingual Plane (docs/libc.md § Multibyte and wide characters). */
#ifndef _STDLIB_H
#define _STDLIB_H

#include <@CONFIG_HEADER@>

#ifndef __MICA_SIZE_T
#define __MICA_SIZE_T
typedef @SIZE_TYPE@ size_t;
#endif

#ifndef __MICA_WCHAR_T
#define __MICA_WCHAR_T
typedef @WCHAR_TYPE@ wchar_t;
#endif

#define NULL ((void *)0)

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define RAND_MAX 32767
#define MB_CUR_MAX ((size_t)3)

typedef struct {
    int quot;
    int rem;
} div_t;

typedef struct {
    long quot;
    long rem;
} ldiv_t;

typedef struct {
    long long quot;
    long long rem;
} lldiv_t;

int abs(int j);
long labs(long j);
long long llabs(long long j);
div_t div(int numer, int denom);
ldiv_t ldiv(long numer, long denom);
lldiv_t lldiv(long long numer, long long denom);
int atoi(const char *s);
long atol(const char *s);
long long atoll(const char *s);
long strtol(const char *s, char **end, int base);
unsigned long strtoul(const char *s, char **end, int base);
long long strtoll(const char *s, char **end, int base);
unsigned long long strtoull(const char *s, char **end, int base);
double atof(const char *s);
double strtod(const char *s, char **end);
float strtof(const char *s, char **end);
long double strtold(const char *s, char **end);
int rand(void);
void srand(unsigned int seed);
void *malloc(size_t size);
void *calloc(size_t nmemb, size_t size);
void *realloc(void *ptr, size_t size);
void free(void *ptr);
void qsort(void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *));
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *));
int atexit(void (*func)(void));
void exit(int status);
void _Exit(int status);
void abort(void);
char *getenv(const char *name);
int system(const char *command);
int mblen(const char *s, size_t n);
int mbtowc(wchar_t *restrict pwc, const char *restrict s, size_t n);
int wctomb(char *s, wchar_t wc);
size_t mbstowcs(wchar_t *restrict pwcs, const char *restrict s, size_t n);
size_t wcstombs(char *restrict s, const wchar_t *restrict pwcs, size_t n);

#endif
