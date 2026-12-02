/* rint: x rounded to an integral value in the rounding mode, which is always to nearest with ties to
   even (C99 §7.12.9.4); nearbyint is the same function (docs/libc.md § math.h). By __mica_integral. */
#include <math.h>

double __mica_integral(double x, int mode);

double rint(double x)
{
    return __mica_integral(x, 4);
}
