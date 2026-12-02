/* expm1, small tier: e^x - 1 (C99 §7.12.6.3, F.9.3.3). e^x = (1 + e) · 2^n by __mica_small_expk, and
   e^x - 1 = (2^n - 1) + 2^n e, the first exact for n up to 53 and 2^n e an exact scaling, so the one
   rounding is the sum's; for |x| <= log 2/2, n is 0 and the result is __mica_small_em1's own. ±0 is
   ±0, -∞ -1, +∞ +∞; past log DBL_MAX ERANGE; below -38 the result is -1 (docs/libc.md § The small
   math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double expm1(double x)
{
    double e;
    int n;

    if (x != x)
        return x;
    if (x > 709.782712893384) {
        if (x != HUGE_VAL)
            errno = ERANGE;
        return HUGE_VAL;
    }
    if (x < -38)
        return -1;
    if (x < 0x1p-54 && x > -0x1p-54)
        return __mica_tiny(x);
    e = __mica_small_expk(x, 0, &n);
    if (n > 53)
        return __mica_scale2(1 + e, n) - 1;
    return (__mica_scale2(1, n) - 1) + __mica_scale2(e, n);
}
