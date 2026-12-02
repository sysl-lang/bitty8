/* scalbn: x · 2^n (C99 §7.12.6.13), as scalbln; ldexp is the same function, FLT_RADIX being 2
   (docs/libc.md § math.h). */
#include <math.h>

double scalbn(double x, int n)
{
    return scalbln(x, n);
}
