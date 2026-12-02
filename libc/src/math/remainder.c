/* remainder: x - n·y, n the nearest integer to x/y with ties to even, exact (C99 §7.12.10.2, F.9.7.2);
   an infinite x or a zero y is a NaN and EDOM. By __mica_remainder. */
#include <math.h>

double __mica_remainder(double x, double y, int nearest, int *quo);

double remainder(double x, double y)
{
    int quo;

    return __mica_remainder(x, y, 1, &quo);
}
