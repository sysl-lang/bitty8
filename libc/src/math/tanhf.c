/* tanhf: tanh of a float, the double result rounded by __mica_narrow (C99 §7.12.5.6; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float tanhf(float x)
{
    return __mica_narrow(tanh(x), 1);
}
