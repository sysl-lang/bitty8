/* trunc: x rounded toward zero to an integral value (C99 §7.12.9.8), by __b8_integral. */
#include <math.h>

double __b8_integral(double x, int mode);

double trunc(double x)
{
    return __b8_integral(x, 0);
}
