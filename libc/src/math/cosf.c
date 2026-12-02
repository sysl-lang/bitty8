/* cosf: cos of a float, the double result rounded (C99 §7.12.4.5; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float cosf(float x)
{
    return __mica_narrow(cos(x), 1);
}
