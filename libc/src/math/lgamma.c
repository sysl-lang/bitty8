/* lgamma: log |Γ(x)| (C99 §7.12.8.3, F.9.5.3). Between -8 and 8 the logarithm of __mica_gamma_small's
   pair, so near the zeros at 1 and 2, where that pair is 1 plus a small part kept whole, the result
   keeps its relative precision; from 8, __mica_lgamma_big; past 2^1000, x (log x - 1) scaled once,
   overflowing with ERANGE; at or below -8, __mica_lgamma_neg. Near the zeros below -2 the error is
   small absolutely, not relatively. Below 2^-54 in magnitude it is -log |x|. lgamma 1 and 2 are +0,
   ±∞ +∞, and a non-positive integer +∞ with ERANGE (a pole) (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double lgamma(double x)
{
    struct __mica_dd g, p;
    double a, s, e;

    if (x != x)
        return x;
    if (x == HUGE_VAL || x == -HUGE_VAL)
        return HUGE_VAL;
    if (x <= 0 && x == floor(x)) {
        errno = ERANGE;
        return HUGE_VAL;
    }
    a = x < 0 ? -x : x;
    if (a < 0x1p-54)
        return -__mica_log_dd(a, 0).hi;
    if (x >= 8) {
        if (x > 0x1p1000) {
            g = __mica_log_dd(x, 0);
            __MICA_TWO_SUM(s, e, g.hi, -1.0);
            p = __mica_mul_dd(x * 0x1p-64, s);
            return __mica_scaled(p.hi + (p.lo + x * 0x1p-64 * (e + g.lo)), 64, 1);
        }
        return __mica_lgamma_big(x).hi;
    }
    if (x > -8) {
        g = __mica_gamma_small(x);
        if (g.hi < 0) {
            g.hi = -g.hi;
            g.lo = -g.lo;
        }
        return __mica_log_dd(g.hi, g.lo).hi;
    }
    return __mica_lgamma_neg(x).hi;
}
