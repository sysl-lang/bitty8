/* tgammaf: tgamma of a float, the double result rounded by __mica_narrow (C99 §7.12.8.4; docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include "__math.h"

float tgammaf(float x)
{
    return __mica_narrow(tgamma(x), 1);
}
