/* floor: the greatest integral value not above x (C99 §7.12.9.2), by __mica_integral. */
#include <math.h>

double __mica_integral(double x, int mode);

double floor(double x)
{
    return __mica_integral(x, 1);
}
