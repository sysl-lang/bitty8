/* acoshf: acosh of a float, the double result rounded (C99 §7.12.5.1; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float acoshf(float x)
{
    return __mica_narrow(acosh(x), 1);
}
