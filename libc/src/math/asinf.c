/* asinf: asin of a float, the double result rounded by __mica_narrow (C99 §7.12.4.2; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float asinf(float x)
{
    return __mica_narrow(asin(x), 1);
}
