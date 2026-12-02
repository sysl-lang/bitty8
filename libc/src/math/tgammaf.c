/* tgammaf: Γ(x) (C99 §7.12.8.4, F.9.5.4). Between -8 and 8, __mica_gammaf_small rounded once; from 8 to
   35.05, e^log Γ(x) with log Γ a pair from __mica_lgammaf_big and __mica_expf_k; below -8, the same through
   __mica_lgammaf_neg, with Γ's sign, that of sin(π x); below -50 the result is ±0 with ERANGE. Below
   2^-26 in magnitude it is 1/x. Γ(±0) is ±∞ with ERANGE (a pole); a negative integer and -∞ are a NaN
   with EDOM; +∞ is +∞; overflow and underflow set ERANGE (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float tgammaf(float x)
{
    struct __mica_ff l;
    float a = x < 0.0f ? -x : x, r;
    int n, neg;

    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x == 0.0f) {
        errno = ERANGE;
        return 1.0f / x;
    }
    if (x < 0.0f && (x == -HUGE_VALF || __mica_kindf(x))) {
        errno = EDOM;
        return NAN;
    }
    if (a < 0x1p-26f) {
        r = 1.0f / x;
        if (r == HUGE_VALF || r == -HUGE_VALF)
            errno = ERANGE;
        return r;
    }
    if (x > 35.05f) {
        errno = ERANGE;
        return HUGE_VALF;
    }
    if (x > -8.0f && x < 8.0f) {
        l = __mica_gammaf_small(x);
        return l.hi + l.lo;
    }
    if (x >= 8.0f) {
        l = __mica_lgammaf_big(x);
        l = __mica_expf_k(l.hi, l.lo, &n);
        return __mica_scaledf(l.hi, l.lo, n, 1);
    }
    /* Γ(x) < 0 exactly when floor(x) is odd, that is when the integer part of |x| is even. */
    neg = __mica_kindf(__mica_integralf(a, 0)) == 1;
    if (x < -50.0f) {
        errno = ERANGE;
        return neg ? -0.0f : 0.0f;
    }
    l = __mica_lgammaf_neg(x);
    l = __mica_expf_k(l.hi, l.lo, &n);
    r = __mica_scaledf(l.hi, l.lo, n, 1);
    return neg ? -r : r;
}
