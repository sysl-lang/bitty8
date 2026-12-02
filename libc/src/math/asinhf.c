/* asinhf: asinh of a float, the double result rounded by __mica_narrow (C99 §7.12.5.2; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float asinhf(float x)
{
    return __mica_narrow(asinh(x), 1);
}
