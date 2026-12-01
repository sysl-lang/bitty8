/* sinhf: sinh of a float, the double result rounded by __b8_narrow (C99 §7.12.5.5; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float sinhf(float x)
{
    return __b8_narrow(sinh(x), 1);
}
