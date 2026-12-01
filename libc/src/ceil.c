/* ceil: the least integral value not below x (C99 §7.12.9.1), by __b8_integral. */
#include <math.h>

double __b8_integral(double x, int mode);

double ceil(double x)
{
    return __b8_integral(x, 2);
}
