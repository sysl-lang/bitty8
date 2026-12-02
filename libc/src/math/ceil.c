/* ceil: the least integral value not below x (C99 §7.12.9.1), by __mica_integral. */
#include <math.h>

double __mica_integral(double x, int mode);

double ceil(double x)
{
    return __mica_integral(x, 2);
}
