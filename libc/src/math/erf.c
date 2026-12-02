/* erf (C99 §7.12.8.1, F.9.5.1): below 0.5 by __mica_erf_small (under 2^-1000 on x · 2^64, scaled back
   once, so a subnormal result rounds once); to 6 as 1 - erfc, erfc a pair from __mica_erfc_core summed
   with 1 exactly; beyond, ±1. ±0 is ±0, ±∞ ±1 (docs/libc.md § Transcendental functions). */
#include <math.h>
#include "__math.h"

double erf(double x)
{
    struct __mica_dd q;
    double a, s, e, r;
    int n;

    if (x != x || x == 0)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-1000) {
        r = __mica_scaled(__mica_erf_small(a * 0x1p64).hi, -64, 1);
    } else if (a < 0.5) {
        r = __mica_erf_small(a).hi;
    } else if (a < 6) {
        q = __mica_erfc_core(a, &n);
        __MICA_TWO_SUM(s, e, 1.0, -__mica_scale2(q.hi, n));
        r = s + (e - __mica_scale2(q.lo, n));
    } else {
        r = 1;
    }
    return x < 0 ? -r : r;
}
