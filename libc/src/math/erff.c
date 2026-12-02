/* erff: erf of a float, the double result rounded by __mica_narrow (C99 §7.12.8.1; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float erff(float x)
{
    return __mica_narrow(erf(x), 1);
}
