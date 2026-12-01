/* lgammaf: lgamma of a float, the double result rounded by __b8_narrow (C99 §7.12.8.3; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float lgammaf(float x)
{
    return __b8_narrow(lgamma(x), 1);
}
