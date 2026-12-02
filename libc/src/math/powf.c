/* powf: x^y (C99 §7.12.7.4, F.9.4.4) as e^(y · log |x|): log |x| as a pair to some 2^-36 by
   __mica_logf_k, its product with y as a pair, the leading part exact, and __mica_expf_k of that, so
   the error of the product, up to 104 times the logarithm's, stays far below the result's last bit.
   The special cases are Annex F's, as pow's: x^±0 and 1^y are 1 (a NaN included), (-1)^±∞ is 1; ±0
   to a negative power is ±∞ for an odd integer, +∞ otherwise, with ERANGE (a pole), to a positive
   one ±0 or +0; |x| < 1 or > 1 to ±∞ is +0 or +∞ as the limit says; (±∞)^y is ±0 or ±∞, the sign
   kept for an odd integer y; a negative finite x to a finite non-integer is a NaN with EDOM;
   overflow and underflow set ERANGE. x = ±2^k to a y making k · y an integer is 2^(k y) exactly, a
   subnormal one without ERANGE (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float powf(float x, float y)
{
    union __mica_fbits v;
    struct __mica_ff l, p;
    float ax, ph, pl, res;
    int ky, neg = 0, n;

    if (y == 0.0f || x == 1.0f)
        return 1.0f;
    if (x != x || y != y)
        return x + y;
    ky = __mica_kindf(y);
    if (x == 0.0f) {
        if (y < 0.0f) {
            errno = ERANGE;
            return ky == 2 ? 1.0f / x : HUGE_VALF;
        }
        return ky == 2 ? x : 0.0f;
    }
    if (y == HUGE_VALF || y == -HUGE_VALF) {
        if (x == -1.0f)
            return 1.0f;
        if ((x < 1.0f && x > -1.0f) == (y > 0.0f))
            return 0.0f;
        return HUGE_VALF;
    }
    if (x == HUGE_VALF || x == -HUGE_VALF) {
        res = y < 0.0f ? 0.0f : HUGE_VALF;
        return x < 0.0f && ky == 2 ? -res : res;
    }
    if (x < 0.0f) {
        if (!ky) {
            errno = EDOM;
            return NAN;
        }
        neg = ky == 2;
    }
    ax = x < 0.0f ? -x : x;
    v.f = ax;
    if (!(v.u & 0x7FFFFF) && __MICA_FFIELD(v)) {
        /* x = ±2^k: exact when k · y is an integer, as the pair of the product shows. */
        p = __mica_mul_ff((float)(__MICA_FFIELD(v) - 127), y);
        if (p.lo == 0.0f && __mica_kindf(p.hi) && p.hi < 200.0f && p.hi > -200.0f) {
            res = __mica_scaledf(1.0f, 0.0f, (int)p.hi, 0);
            return neg ? -res : res;
        }
    }
    pl = 0.0f;
    if (y > 0x1p31f || y < -0x1p31f) {
        /* |log x| is at least 2^-24, so |y log x| is at least 128. */
        ph = (ax > 1.0f) == (y > 0.0f) ? 128.0f : -128.0f;
    } else {
        l = __mica_logf_k(ax, 0.0f);
        p = __mica_mul_ff(y, l.hi);
        __MICA_FFAST_TWO_SUM(ph, pl, p.hi, p.lo + y * l.lo);
    }
    if (ph > 89.0f) {
        errno = ERANGE;
        return neg ? -HUGE_VALF : HUGE_VALF;
    }
    if (ph < -104.0f) {
        errno = ERANGE;
        return neg ? -0.0f : 0.0f;
    }
    p = __mica_expf_k(ph, pl, &n);
    res = __mica_scaledf(p.hi, p.lo, n, 1);
    return neg ? -res : res;
}
