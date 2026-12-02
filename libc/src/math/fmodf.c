/* fmodf: x - n·y for floats, n the quotient truncated, exact and with x's sign (C99 §7.12.10.1,
   F.9.7.1); an infinite x or a zero y is a NaN and EDOM. By __mica_remainderf. */
#include <math.h>
#include "__math.h"

float fmodf(float x, float y)
{
    int quo;

    return __mica_remainderf(x, y, 0, &quo);
}
