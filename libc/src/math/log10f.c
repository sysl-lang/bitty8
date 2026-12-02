/* log10f: log10 of a float, the double result rounded (C99 §7.12.6.8; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float log10f(float x)
{
    return __mica_narrow(log10(x), 1);
}
