/* tgamma: Γ(x) (C99 §7.12.8.4, F.9.5.4). Between -8 and 8, __b8_gamma_small rounded once; from 8 to
   171.7, e^log Γ(x) with log Γ a pair from __b8_lgamma_big and __b8_expk; below -8, the same through
   __b8_lgamma_neg, with Γ's sign, that of sin(π x); below -190 the result is ±0 with ERANGE. Below
   2^-54 in magnitude it is 1/x. Γ(±0) is ±∞ with ERANGE (a pole); a negative integer and -∞ are a NaN
   with EDOM; +∞ is +∞; overflow and underflow set ERANGE (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double tgamma(double x)
{
    union __b8_dbits v;
    struct __b8_dd l, y;
    double a, r, f;
    int n, neg;

    if (x != x || x == HUGE_VAL)
        return x;
    if (x == 0) {
        errno = ERANGE;
        return 1 / x;
    }
    if (x < 0 && (x == -HUGE_VAL || x == floor(x))) {
        errno = EDOM;
        v.u = __B8_DNAN;
        return v.d;
    }
    a = x < 0 ? -x : x;
    if (a < 0x1p-54) {
        r = 1 / x;
        if (r == HUGE_VAL || r == -HUGE_VAL)
            errno = ERANGE;
        return r;
    }
    if (x > 171.7) {
        errno = ERANGE;
        return HUGE_VAL;
    }
    if (x > -8 && x < 8)
        return __b8_gamma_small(x).hi;
    if (x >= 8) {
        l = __b8_lgamma_big(x);
        y = __b8_expk(l.hi, l.lo, &n);
        return __b8_scaled(y.hi, n, 1);
    }
    /* Γ(x) < 0 exactly when floor(x) is odd. */
    f = floor(x) * 0.5;
    neg = f != floor(f);
    if (x < -190) {
        errno = ERANGE;
        return neg ? -0.0 : 0;
    }
    l = __b8_lgamma_neg(x);
    y = __b8_expk(l.hi, l.lo, &n);
    r = __b8_scaled(y.hi, n, 1);
    return neg ? -r : r;
}
