/* expm1: e^x - 1 (C99 §7.12.6.3, F.9.3.3), accurate near 0: e^x = y · 2^n by __mica_expk, and
   y · 2^n - 1 is summed exactly before the one rounding, so for |x| <= log 2/64, where n is 0 and y's
   table entry 1, the result is the kernel's r + r^2 Q(r) itself. ±0 is ±0, -∞ -1, +∞ +∞; past
   log DBL_MAX ERANGE; below -38 the result is -1 (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double expm1(double x)
{
    struct __mica_dd y;
    double s, e;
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
    y = __mica_expk(x, 0, &n);
    __MICA_TWO_SUM(s, e, __mica_scale2(y.hi, n), -1.0);
    return s + (e + __mica_scale2(y.lo, n));
}
