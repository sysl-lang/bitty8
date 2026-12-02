/* atan2f: atan2 of floats, the double result rounded by __mica_narrow (C99 §7.12.4.4; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float atan2f(float y, float x)
{
    return __mica_narrow(atan2(y, x), 1);
}
