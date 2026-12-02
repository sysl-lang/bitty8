/* pow, small tier (C99 §7.12.7.4, F.9.4.4): e^(y · log |x|) with the product a pair from
   __mica_small_ylogx and its exponential by __mica_small_expk, scaled once. The special cases are the
   exact tier's, Annex F's: x^±0 and 1^y are 1 (a NaN included), (-1)^±∞ is 1; ±0 to a negative power
   is ±∞ for an odd integer, +∞ otherwise, with ERANGE (a pole), to a positive one ±0 or +0; |x| < 1 or
   > 1 to ±∞ is +0 or +∞ as the limit says; (±∞)^y is ±0 or ±∞, the sign kept for an odd integer y; a
   negative finite x to a finite non-integer is a NaN with EDOM; overflow and underflow set ERANGE. For
   x = ±2^k with k y an integer the result is 2^(k y) exactly, and a tiny one is no error
   (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

/* x rounded to the nearest integer for |x| < 2^52. */
static double nearest(double x)
{
    return (x + 0x1p52) - 0x1p52;
}

/* 0 when y is not an integer, 1 when it is an even one, 2 an odd one. */
static int kind(double y)
{
    double a = y < 0 ? -y : y;

    if (a >= 0x1p53)
        return 1;
    if (a < 0x1p52 && a != nearest(a))
        return 0;
    a *= 0.5;
    return a != nearest(a) ? 2 : 1;
}

double pow(double x, double y)
{
    union __mica_dbits v;
    struct __mica_dd p;
    double ax, res;
    int ky, neg = 0, n;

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
    p = __mica_small_ylogx(ax, y);
    if (p.hi > 709.79) {
        errno = ERANGE;
        return neg ? -HUGE_VAL : HUGE_VAL;
    }
    if (p.hi < -745.2) {
        errno = ERANGE;
        return neg ? -0.0 : 0;
    }
    res = 1 + __mica_small_expk(p.hi, p.lo, &n);
    /* x = ±2^k with k y an integer leaves e^r 1 exactly — the pair is within 2^-55 of n log 2, and k y
       any further from an integer puts it 2^-44 away — and the result is exact. */
    v.d = ax;
    res = __mica_small_scaled(res, n, res != 1 || (v.u & __MICA_DFRAC) || !((v.b[7] & 0x7F) | (v.b[6] & 0xF0)));
    return neg ? -res : res;
}
