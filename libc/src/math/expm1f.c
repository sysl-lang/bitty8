/* expm1f: expm1 of a float, the double result rounded by __mica_narrow (C99 §7.12.6.3; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float expm1f(float x)
{
    return __mica_narrow(expm1(x), 1);
}
