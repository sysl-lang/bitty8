/* round: x rounded to the nearest integral value, halfway cases away from zero (C99 §7.12.9.6), by
   __mica_integral. */
#include <math.h>

double __mica_integral(double x, int mode);

double round(double x)
{
    return __mica_integral(x, 3);
}
