/* pow: x^y (C99 §7.12.7.4, F.9.4.4) as e^(y · log |x|): log |x| as a pair to some 2^-66 by
   __mica_log_dd, its product with y as a pair, and __mica_expk of that, so the error of the product, up to
   745 times the logarithm's, stays far below the result's last bit. The special cases are Annex F's:
   x^±0 and 1^y are 1 (a NaN included), (-1)^±∞ is 1; ±0 to a negative power is ±∞ for an odd
   integer, +∞ otherwise, with ERANGE (a pole), to a positive one ±0 or +0; |x| < 1 or > 1 to ±∞ is
   +0 or +∞ as the limit says; (±∞)^y is ±0 or ±∞, the sign kept for an odd integer y; a negative
   finite x to a finite non-integer is a NaN with EDOM; overflow and underflow set ERANGE. A tiny
   result counts as exact only for x a power of two and an integer exponent y · log2 x
   (docs/libc.md § Range errors). */
#include <math.h>
#include <errno.h>
#include "__math.h"

/* 0 when y is not an integer, 1 when it is an even one, 2 an odd one. */
static int kind(double y)
{
    union __mica_dbits v;
    unsigned long long frac;
    int field, shift;

    v.d = y;
    field = ((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4);
    if (field >= 1076)
        return 1;
    if (field < 1023)
        return y == 0 ? 1 : 0;
    shift = 1075 - field;
    frac = v.u | __MICA_DHIDDEN;
    if (frac & ((1ull << shift) - 1))
        return 0;
    return (int)(frac >> shift & 1) + 1;
}

double pow(double x, double y)
{
    union __mica_dbits v;
    struct __mica_dd l, p, r;
    double ax, ph, pl, res;
    int ky, neg = 0, n, k;

    if (y == 0 || x == 1)
        return 1;
    if (x != x || y != y)
        return x + y;
    ky = kind(y);
    if (x == 0) {
        if (y < 0) {
            errno = ERANGE;
            return ky == 2 ? 1 / x : HUGE_VAL;
        }
        return ky == 2 ? x : 0;
    }
    if (y == HUGE_VAL || y == -HUGE_VAL) {
        if (x == -1)
            return 1;
        if ((x < 1 && x > -1) == (y > 0))
            return 0;
        return HUGE_VAL;
    }
    if (x == HUGE_VAL || x == -HUGE_VAL) {
        res = y < 0 ? 0 : HUGE_VAL;
        return x < 0 && ky == 2 ? -res : res;
    }
    if (x < 0) {
        if (!ky) {
            errno = EDOM;
            v.u = __MICA_DNAN;
            return v.d;
        }
        neg = ky == 2;
    }
    ax = x < 0 ? -x : x;
    l = __mica_log_dd(ax, 0);
    p = __mica_mul_dd(y, l.hi);
    __MICA_FAST_TWO_SUM(ph, pl, p.hi, p.lo + y * l.lo);
    if (ph > 709.79) {
        errno = ERANGE;
        return neg ? -HUGE_VAL : HUGE_VAL;
    }
    if (ph < -745.2) {
        errno = ERANGE;
        return neg ? -0.0 : 0;
    }
    v.d = ax;
    k = (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1023;
    v.u &= __MICA_DFRAC;
    if (!v.u && k > -1023) {
        /* x = ±2^k: exact when k · y is an integer, as the pair of the product shows. */
        r = __mica_mul_dd((double)k, y);
        if (r.lo == 0 && kind(r.hi)) {
            res = __mica_scaled(1, (int)r.hi, 0);
            return neg ? -res : res;
        }
    }
    r = __mica_expk(ph, pl, &n);
    res = __mica_scaled(r.hi, n, 1);
    return neg ? -res : res;
}
