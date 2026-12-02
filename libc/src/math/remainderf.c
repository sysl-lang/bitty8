/* remainderf: x - n·y for floats, n the nearest integer to x/y with ties to even, exact (C99
   §7.12.10.2, F.9.7.2); an infinite x or a zero y is a NaN and EDOM. By __mica_remainderf. */
#include <math.h>
#include "__math.h"

float remainderf(float x, float y)
{
    int quo;

    return __mica_remainderf(x, y, 1, &quo);
}
