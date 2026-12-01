/* rint: x rounded to an integral value in the rounding mode, which is always to nearest with ties to
   even (C99 §7.12.9.4); nearbyint is the same function (docs/libc.md § math.h). By __b8_integral. */
#include <math.h>

double __b8_integral(double x, int mode);

double rint(double x)
{
    return __b8_integral(x, 4);
}
