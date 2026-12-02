/* cbrtf: cbrt of a float, the double result rounded (C99 §7.12.7.1; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float cbrtf(float x)
{
    return __mica_narrow(cbrt(x), 1);
}
