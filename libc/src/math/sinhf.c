/* sinhf (C99 §7.12.5.5, F.9.2.5): for |x| < 0.5, x + x^3 S(x^2), S a minimax polynomial of degree 2
   fitted for this library by the Remez algorithm to 2^-32.8 of the result; beyond, by __mica_ehalff,
   which overflows (ERANGE) past 89.4159851. ±0, ±∞ and a tiny x are themselves, a subnormal one with
   ERANGE (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float sinhf(float x)
{
    float a = x < 0.0f ? -x : x, z;

    if (x != x || a == HUGE_VALF)
        return x + x;
    if (a < 0x1p-12f)
        return __mica_tinyf(x);
    if (a < 0.5f) {
        z = x * x;
        return x + x * z * (0x1.555556p-3f + z * (0x1.110fbcp-7f + z * 0x1.a2b29ep-13f));
    }
    if (a > 89.5f) {
        errno = ERANGE;
        a = HUGE_VALF;
    } else {
        a = __mica_ehalff(a, -1.0f);
    }
    return x < 0.0f ? -a : a;
}
