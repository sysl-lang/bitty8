/* tgamma, small tier: Γ(x) (C99 §7.12.8.4, F.9.5.4). From 3 to 171.7, e^log Γ(x) with log Γ a pair
   from __mica_small_lgamma_big and __mica_small_expk; between -3 and 3, x = k + t with k the nearest
   integer, Γ(1 + t) = 1/(1 + t w) by __mica_small_rgam, times the factors t + 1 ... t + k - 1 or divided
   by t - 0 ... t + k, one quotient at the end; at or below -3, -π/(x sin(π x) Γ(-x)), Γ(-x) found the
   first way and kept apart from its power of two, with Γ's sign, that of sin(π x); below -190 the
   result is ±0 with ERANGE. Below 2^-54 in magnitude it is 1/x. Γ(±0) is ±∞ with ERANGE (a pole); a
   negative integer and -∞ are a NaN with EDOM; +∞ is +∞; overflow and underflow set ERANGE
   (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PI 0x1.921fb54442d18p+1

/* Γ(a) = (result) · 2^n for 3 <= a <= 190. */
static double far(double a, int *n)
{
    struct __mica_dd p;

    p = __mica_small_lgamma_big(a, 1);
    return 1 + __mica_small_expk(p.hi, p.lo, n);
}

double tgamma(double x)
{
    union __mica_dbits v;
    double a, r, f, t;
    int n, neg, k, i;

    if (x != x || x == HUGE_VAL)
        return x;
    if (x == 0) {
        errno = ERANGE;
        return 1 / x;
    }
    if (x < 0 && (x <= -0x1p52 || x == (x - 0x1p52) + 0x1p52)) {
        errno = EDOM;
        v.u = __MICA_DNAN;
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
    if (x >= 3) {
        r = far(x, &n);
        return __mica_small_scaled(r, n, 1);
    }
    if (x > -3) {
        k = (int)(x < 0 ? x - 0.5 : x + 0.5);
        t = x - k;
        f = 1 + t * __mica_small_rgam(t, 0);
        r = 1;
        for (i = 1; i < k; i++)
            r *= t + i;
        for (i = 0; i <= -k; i++)
            f *= t - i;
        return r / f;
    }
    /* Γ(x) < 0 exactly when floor(x) is odd: f = -floor(x), x not an integer and above -2^52, from x's
       nearest integer. */
    f = -((x - 0x1p52) + 0x1p52);
    if (f < a)
        f += 1;
    f *= 0.5;
    neg = f != (f + 0x1p52) - 0x1p52;
    if (x < -190) {
        errno = ERANGE;
        return neg ? -0.0 : 0;
    }
    r = far(a, &n);
    r = PI / (a * __mica_small_sinpi(x) * r);
    r = __mica_small_scaled(r, -n, 1);
    return neg ? -r : r;
}
