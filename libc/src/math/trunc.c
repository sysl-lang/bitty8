/* trunc: x rounded toward zero to an integral value (C99 §7.12.9.8), by __mica_integral. */
#include <math.h>

double __mica_integral(double x, int mode);

double trunc(double x)
{
    return __mica_integral(x, 0);
}
