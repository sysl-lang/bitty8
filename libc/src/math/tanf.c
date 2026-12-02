/* tanf: tan of a float, the double result rounded by __mica_narrow (C99 §7.12.4.7; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float tanf(float x)
{
    return __mica_narrow(tan(x), 1);
}
