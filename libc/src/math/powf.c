/* powf: pow of floats, the double result rounded by __mica_narrow; a tiny result counts as exact when
   the rounding to float loses nothing, the double result being exact whenever the value is
   (C99 §7.12.7.4; docs/libc.md § Transcendental functions). */
#include <math.h>
#include "__math.h"

float powf(float x, float y)
{
    return __mica_narrow(pow(x, y), 0);
}
