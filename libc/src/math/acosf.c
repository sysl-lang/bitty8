/* acosf: acos of a float, the double result rounded (C99 §7.12.4.1; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float acosf(float x)
{
    return __mica_narrow(acos(x), 1);
}
