/* memchr: the first of the n bytes at s equal to (unsigned char)c, or NULL (C99 §7.21.5.1). Derived
   from PDCLib's functions/string/memchr.c (PDCLib, the Public Domain C Library, by Martin Baute and
   contributors, CC0 1.0, https://github.com/DevSolar/pdclib at commit
   38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = s;

    for (; n; n--, p++)
        if (*p == (unsigned char)c)
            return (void *)p;
    return NULL;
}
