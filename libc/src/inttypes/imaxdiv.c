/* imaxdiv: the quotient and remainder of numer / denom in one structure (C99 §7.8.2.2), the quotient
   rounded toward zero. */
#include <inttypes.h>

imaxdiv_t imaxdiv(intmax_t numer, intmax_t denom)
{
    imaxdiv_t r;

    r.quot = numer / denom;
    r.rem = numer % denom;
    return r;
}
