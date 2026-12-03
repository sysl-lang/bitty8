/* strcoll: compares a and b as the locale's LC_COLLATE orders them (C99 §7.21.4.3); the one locale is
   "C", whose order is strcmp's, of unsigned char. Derived from PDCLib's functions/string/strcoll.c
   (PDCLib, the Public Domain C Library, by Martin Baute and contributors, CC0 1.0,
   https://github.com/DevSolar/pdclib at commit 38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

int strcoll(const char *a, const char *b)
{
    return strcmp(a, b);
}
