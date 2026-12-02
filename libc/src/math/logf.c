/* logf: log of a float, the double result rounded (C99 §7.12.6.7; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float logf(float x)
{
    return __mica_narrow(log(x), 1);
}
