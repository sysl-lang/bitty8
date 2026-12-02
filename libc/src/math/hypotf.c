/* hypotf: hypot of floats, the double result rounded by __mica_narrow; a tiny result counts as exact
   when the rounding to float loses nothing (C99 §7.12.7.3; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float hypotf(float x, float y)
{
    return __mica_narrow(hypot(x, y), 0);
}
