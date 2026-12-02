/* modff: the float x's integral part in *ip and its fractional part as the result, both with x's sign
   and both exact, on its own bits by __mica_integralf; an infinity is its own integral part with a
   zero fraction, a NaN both (C99 §7.12.6.12, F.9.3.12). */
#include <math.h>
#include "__math.h"

float modff(float x, float *ip)
{
    float t;

    if (x != x) {
        *ip = x;
        return x;
    }
    t = __mica_integralf(x, 0);
    *ip = t;
    return copysignf(x == t ? 0.0f : x - t, x);
}
