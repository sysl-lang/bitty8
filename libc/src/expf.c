/* expf: exp of a float, the double result rounded by __b8_narrow (C99 §7.12.6.1; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float expf(float x)
{
    return __b8_narrow(exp(x), 1);
}
