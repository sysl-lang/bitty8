/* tgamma, small tier: Γ(x) (C99 §7.12.8.4, F.9.5.4) as a quotient of two pairs, rounded once. From 3
   to 171.7, e^log Γ(x) with log Γ a pair from __mica_small_lgamma_big and __mica_small_expk; between -3
   and 3, x = k + t with k the nearest integer, Γ(1 + t) = 1/(1 + t w) by __mica_small_rgam with t w a
   pair, times the factors t + 1 ... t + k - 1 or divided by t - 0 ... t + k (each exact); at or below
   -3, π/(|x| |sin(π x)| Γ(-x)), Γ(-x) = (1 + e) 2^n found the first way with 1 + e kept as a pair, and
   Γ's sign that of sin(π x); below -190 the result is ±0 with ERANGE. Below 2^-54 in magnitude it is
   1/x. Γ(±0) is ±∞ with ERANGE (a pole); a negative integer and -∞ are a NaN with EDOM; +∞ is +∞;
   overflow and underflow set ERANGE (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PI_HI 0x1.921fb54442d18p+1
#define PI_LO 0x1.1a62633145c07p-53
#define G_HI 0x1.2788cfc6fb619p-1

/* *p = *p · (b + c), c below an ulp of b, to some 2^-70: with a = p->hi and a_h, b_h their top 21 bits,
   a_h b_h and (a - a_h) b_h are exact and only a (b - b_h) and the low parts' products, some 2^-19 of
   the whole, are rounded; the result's low part may be as large as 2^-19 of its high one. */
static void mul(struct __mica_dd *p, double b, double c)
{
    double a = p->hi, ah, bh;

    __MICA_HI21(ah, a);
    __MICA_HI21(bh, b);
    p->hi = ah * bh;
    p->lo = ((a - ah) * bh + a * (b - bh)) + (p->lo * b + a * c);
}

/* Γ(a) = (1 + result) · 2^n for 3 <= a <= 190. */
static double far(double a, int *n)
{
    struct __mica_dd p;

    p = __mica_small_lgamma_big(a, 1);
    return __mica_small_expk(p.hi, p.lo, n);
}

double tgamma(double x)
{
    union __mica_dbits v;
    struct __mica_dd u, d, q, *m;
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
        return __mica_small_scaled(1 + r, n, 1);
    }
    neg = 0;
    n = 0;
    if (x > -3) {
        /* u/d with d = (1 + t w) · t ... (t + k) for k <= 0, and u = (t + 1) ... (t + k - 1) above. */
        k = (int)(x < 0 ? x - 0.5 : x + 0.5);
        t = x - k;
        r = __mica_small_rgam(t, 2);
        f = G_HI + r;
        d.hi = t;
        d.lo = 0;
        mul(&d, f, (G_HI - f) + r);
        f = 1 + d.hi;
        d.lo = ((1 - f) + d.hi) + d.lo;
        d.hi = f;
        u.hi = 1;
        u.lo = 0;
        m = &u;
        i = 1;
        if (k <= 0) {
            m = &d;
            i = k;
            k = 1;
        }
        for (; i < k; i++)
            mul(m, t + i, 0);
    } else {
        /* Γ(x) < 0 exactly when floor(x) is odd: f = -floor(x), x not an integer and above -2^52,
           from x's nearest integer. */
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
        n = -n;
        u.hi = PI_HI;
        u.lo = PI_LO;
        d.hi = a;
        d.lo = 0;
        mul(&d, __mica_small_sinpi(x), 0);
        f = 1 + r;
        mul(&d, f, (1 - f) + r);
    }
    /* u/d rounded once: d made a pair whose low part is below an ulp of its high one, then the
       quotient of the leading parts corrected by what u - q d leaves. */
    f = d.hi + d.lo;
    d.lo -= f - d.hi;
    t = u.hi / f;
    q.hi = t;
    q.lo = 0;
    mul(&q, f, d.lo);
    r = __mica_small_scaled(t + (((u.hi - q.hi) - q.lo) + u.lo) / f, n, 1);
    return neg ? -r : r;
}
