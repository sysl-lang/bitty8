/* exp2f: exp2 of a float, the double result rounded by __mica_narrow, a tiny result exact for an
   integer x when the rounding loses nothing (C99 §7.12.6.2; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float exp2f(float x)
{
    return __mica_narrow(exp2(x), x != floor(x));
}
