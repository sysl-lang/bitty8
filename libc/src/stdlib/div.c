/* div: the quotient and remainder of numer / denom in one structure (C99 §7.20.6.2), the quotient
   rounded toward zero (§6.5.5p6). Derived from PDCLib's functions/stdlib/div.c (PDCLib, the Public
   Domain C Library, by Martin Baute and contributors, CC0 1.0, https://github.com/DevSolar/pdclib at
   commit 38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <stdlib.h>

div_t div(int numer, int denom)
{
    div_t r;

    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
