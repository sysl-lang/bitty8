/* log2f: log2 of a float, the double result rounded (C99 §7.12.6.10; docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

float log2f(float x)
{
    return __mica_narrow(log2(x), 1);
}
