/* Extended multibyte and wide character utilities (C99 §7.24, docs/libc.md § Multibyte and wide
   characters), but for the wide input and output. wchar_t is @WCHAR_TYPE@, 16 bits and unsigned, and
   holds one character of the Basic Multilingual Plane, U+0000 to U+FFFF, the surrogates D800-DFFF
   aside; wint_t is unsigned int, and WEOF 0xFFFF, a noncharacter. The "C" locale's multibyte encoding
   is UTF-8 of one to three bytes, MB_CUR_MAX; it has no shift states, so mbstate_t only holds a
   character mbrtowc has read part of. Each function is its own member of libc.b8a. */
#ifndef _WCHAR_H
#define _WCHAR_H

#include <@CONFIG_HEADER@>

#ifndef __MICA_SIZE_T
#define __MICA_SIZE_T
typedef @SIZE_TYPE@ size_t;
#endif

#ifndef __MICA_WCHAR_T
#define __MICA_WCHAR_T
typedef @WCHAR_TYPE@ wchar_t;
#endif

#ifndef __MICA_WINT_T
#define __MICA_WINT_T
typedef unsigned int wint_t;
#endif

/* The bits of a character read so far and the continuation bytes it still needs, none in the initial
   state, which a zeroed mbstate_t describes. */
typedef struct {
    unsigned short __wc;
    unsigned char __need;
} mbstate_t;

#define NULL ((void *)0)

#define WCHAR_MIN @WCHAR_MIN@
#define WCHAR_MAX @WCHAR_MAX@
#ifndef WEOF
#define WEOF 0xFFFFu
#endif

double wcstod(const wchar_t *restrict s, wchar_t **restrict end);
float wcstof(const wchar_t *restrict s, wchar_t **restrict end);
long double wcstold(const wchar_t *restrict s, wchar_t **restrict end);
long wcstol(const wchar_t *restrict s, wchar_t **restrict end, int base);
long long wcstoll(const wchar_t *restrict s, wchar_t **restrict end, int base);
unsigned long wcstoul(const wchar_t *restrict s, wchar_t **restrict end, int base);
unsigned long long wcstoull(const wchar_t *restrict s, wchar_t **restrict end, int base);

wchar_t *wcscpy(wchar_t *restrict s1, const wchar_t *restrict s2);
wchar_t *wcsncpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);
wchar_t *wmemcpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);
wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2, size_t n);
wchar_t *wcscat(wchar_t *restrict s1, const wchar_t *restrict s2);
wchar_t *wcsncat(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);
int wcscmp(const wchar_t *s1, const wchar_t *s2);
int wcscoll(const wchar_t *s1, const wchar_t *s2);
int wcsncmp(const wchar_t *s1, const wchar_t *s2, size_t n);
size_t wcsxfrm(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n);
int wmemcmp(const wchar_t *s1, const wchar_t *s2, size_t n);
wchar_t *wcschr(const wchar_t *s, wchar_t c);
size_t wcscspn(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsrchr(const wchar_t *s, wchar_t c);
size_t wcsspn(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2);
wchar_t *wcstok(wchar_t *restrict s1, const wchar_t *restrict s2, wchar_t **restrict ptr);
wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n);
size_t wcslen(const wchar_t *s);
wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n);

wint_t btowc(int c);
int wctob(wint_t c);
int mbsinit(const mbstate_t *ps);
size_t mbrlen(const char *restrict s, size_t n, mbstate_t *restrict ps);
size_t mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n, mbstate_t *restrict ps);
size_t wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict ps);
size_t mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len, mbstate_t *restrict ps);
size_t wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t len, mbstate_t *restrict ps);

#endif
