/* floor: the greatest integral value not above x (C99 §7.12.9.2), by __b8_integral. */
#include <math.h>

double __b8_integral(double x, int mode);

double floor(double x)
{
    return __b8_integral(x, 1);
}
