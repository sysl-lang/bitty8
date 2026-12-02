/* atanf: atan of a float, the double result rounded by __mica_narrow (C99 §7.12.4.3; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float atanf(float x)
{
    return __mica_narrow(atan(x), 1);
}
