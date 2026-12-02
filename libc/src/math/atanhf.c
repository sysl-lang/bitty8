/* atanhf: atanh of a float, the double result rounded by __mica_narrow (C99 §7.12.5.3; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float atanhf(float x)
{
    return __mica_narrow(atanh(x), 1);
}
