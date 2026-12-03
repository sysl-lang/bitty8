/* strspn: the length of the longest prefix of s made only of characters of accept (C99 §7.21.5.6); an
   empty accept gives 0. Derived from PDCLib's functions/string/strspn.c (PDCLib, the Public Domain C
   Library, by Martin Baute and contributors, CC0 1.0, https://github.com/DevSolar/pdclib at commit
   38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

size_t strspn(const char *s, const char *accept)
{
    size_t n = 0;

    for (; s[n]; n++) {
        const char *a = accept;

        while (*a && *a != s[n])
            a++;
        if (!*a)
            break;
    }
    return n;
}
