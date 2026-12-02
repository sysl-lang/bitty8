/* sinf: sin of a float, the double result rounded by __mica_narrow (C99 §7.12.4.6; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float sinf(float x)
{
    return __mica_narrow(sin(x), 1);
}
