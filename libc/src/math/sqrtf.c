/* sqrtf: the square root of a float, correctly rounded: the double square root rounded to a float,
   which rounding twice cannot spoil, since a double carries more than twice a float's 24 bits and
   two more (C99 §7.12.7.5; docs/libc.md § math.h). */
#include <math.h>

float sqrtf(float x)
{
    return (float)sqrt(x);
}
