/* fmod: x - n·y, n the quotient truncated, exact and with x's sign (C99 §7.12.10.1, F.9.7.1); an
   infinite x or a zero y is a NaN and EDOM. By __mica_remainder. */
#include <math.h>

double __mica_remainder(double x, double y, int nearest, int *quo);

double fmod(double x, double y)
{
    int quo;

    return __mica_remainder(x, y, 0, &quo);
}
