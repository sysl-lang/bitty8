/* log1pf: log1p of a float, the double result rounded by __mica_narrow (C99 §7.12.6.9; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float log1pf(float x)
{
    return __mica_narrow(log1p(x), 1);
}
