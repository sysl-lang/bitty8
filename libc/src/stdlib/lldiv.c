/* lldiv: the quotient and remainder of numer / denom in one structure (C99 §7.20.6.2), the quotient
   rounded toward zero. */
#include <stdlib.h>

lldiv_t lldiv(long long numer, long long denom)
{
    lldiv_t r;

    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
