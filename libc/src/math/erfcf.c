/* erfcf: erfc of a float, the double result rounded by __mica_narrow (C99 §7.12.8.2; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float erfcf(float x)
{
    return __mica_narrow(erfc(x), 1);
}
