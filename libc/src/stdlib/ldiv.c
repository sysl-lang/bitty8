/* ldiv: the quotient and remainder of numer / denom in one structure (C99 §7.20.6.2), the quotient
   rounded toward zero. */
#include <stdlib.h>

ldiv_t ldiv(long numer, long denom)
{
    ldiv_t r;

    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
