/* coshf: cosh of a float, the double result rounded by __mica_narrow (C99 §7.12.5.4; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float coshf(float x)
{
    return __mica_narrow(cosh(x), 1);
}
