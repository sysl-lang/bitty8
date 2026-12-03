/* strpbrk: the first character of s that is a character of accept, or NULL; the terminating null
   characters are not looked for (C99 §7.21.5.4). Derived from PDCLib's functions/string/strpbrk.c
   (PDCLib, the Public Domain C Library, by Martin Baute and contributors, CC0 1.0,
   https://github.com/DevSolar/pdclib at commit 38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

char *strpbrk(const char *s, const char *accept)
{
    for (; *s; s++) {
        const char *a;

        for (a = accept; *a; a++)
            if (*a == *s)
                return (char *)s;
    }
    return NULL;
}
