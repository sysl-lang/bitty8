/* atan (C99 §7.12.4.3, F.9.1.3): for |x| <= 1 by __mica_atan_k at the nearest sixteenth, beyond by
   __mica_atan_big; past 2^66 the answer is π/2 rounded. ±0 is ±0, a tiny x itself, ±∞ ±π/2
   (docs/libc.md § Transcendental functions). */
#include <math.h>
#include "__math.h"

#define PIO2_HI 0x1.921fb54442d18p+0

double atan(double x)
{
    double a, r;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-27)
        return __mica_tiny(x);
    if (a > 0x1p66)
        r = PIO2_HI;
    else if (a <= 1)
        r = __mica_atan_k(a, 0, (int)(a * 16 + 0.5)).hi;
    else
        r = __mica_atan_big(a).hi;
    return x < 0 ? -r : r;
}
