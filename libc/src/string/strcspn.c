/* strcspn: the length of the longest prefix of s holding no character of reject (C99 §7.21.5.3); an
   empty reject gives strlen(s). Derived from PDCLib's functions/string/strcspn.c (PDCLib, the Public
   Domain C Library, by Martin Baute and contributors, CC0 1.0, https://github.com/DevSolar/pdclib at
   commit 38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

size_t strcspn(const char *s, const char *reject)
{
    size_t n = 0;

    for (; s[n]; n++) {
        const char *r;

        for (r = reject; *r; r++)
            if (*r == s[n])
                return n;
    }
    return n;
}
