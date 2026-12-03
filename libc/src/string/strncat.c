/* strncat: appends at most n characters of src, and then a null character, to dst, whose terminator
   the first is written over (C99 §7.21.3.2); src's characters after a null are not appended, so dst
   gains at most n + 1 bytes. Derived from PDCLib's functions/string/strncat.c (PDCLib, the Public
   Domain C Library, by Martin Baute and contributors, CC0 1.0, https://github.com/DevSolar/pdclib at
   commit 38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

char *strncat(char *restrict dst, const char *restrict src, size_t n)
{
    char *d = dst;

    while (*d)
        d++;
    for (; n && *src; n--)
        *d++ = *src++;
    *d = '\0';
    return dst;
}
