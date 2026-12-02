/* lgammaf: log |Γ(x)| (C99 §7.12.8.3, F.9.5.3). From 0.5 to 2.5, near the zeros at 1 and 2, log(1/Γ(1 + t))
   and log(1 + t) with t = x - 1 or x - 2, each the logarithm of 1 plus a small part kept whole as a
   pair, so the result keeps its relative precision; elsewhere between -8 and 8 the logarithm of
   __mica_gammaf_small's pair; from 8, __mica_lgammaf_big; past 2^40, x (log x - 1) scaled once,
   overflowing with ERANGE; at or below -8, __mica_lgammaf_neg. Near the zeros below -2 the error is small
   absolutely, not relatively. Below 2^-30 in magnitude it is -log |x|. lgamma 1 and 2 are +0, ±∞ +∞,
   and a non-positive integer +∞ with ERANGE (a pole) (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float lgammaf(float x)
{
    struct __mica_ff g, l, m;
    float a = x < 0.0f ? -x : x, t, h, e;

    if (x != x)
        return x + x;
    if (a == HUGE_VALF)
        return HUGE_VALF;
    if (x <= 0.0f && __mica_kindf(x)) {
        errno = ERANGE;
        return HUGE_VALF;
    }
    if (a < 0x1p-30f) {
        l = __mica_logf_k(a, 0.0f);
        return 0.0f - (l.hi + l.lo);
    }
    if (x >= 8.0f) {
        if (x >= 0x1p40f) {
            l = __mica_logf_k(x, 0.0f);
            __MICA_FTWO_SUM(h, e, l.hi, -1.0f);
            m = __mica_mul_ff(x * 0x1p-64f, h);
            return __mica_scaledf(m.hi, m.lo + x * 0x1p-64f * (e + l.lo), 64, 1);
        }
        l = __mica_lgammaf_big(x);
        return l.hi + l.lo;
    }
    if (x <= -8.0f) {
        l = __mica_lgammaf_neg(x);
        return l.hi + l.lo;
    }
    if (x >= 0.5f && x < 2.5f) {
        t = x < 1.5f ? x - 1.0f : x - 2.0f;
        g = __mica_rgamf(t);
        __MICA_FTWO_SUM(h, e, 1.0f, g.hi);
        l = __mica_logf_k(h, e + g.lo);
        if (x < 1.5f)
            return 0.0f - (l.hi + l.lo);
        __MICA_FTWO_SUM(h, e, 1.0f, t);
        m = __mica_logf_k(h, e);
        __MICA_FTWO_SUM(h, e, m.hi, -l.hi);
        return h + (e + m.lo - l.lo);
    }
    g = __mica_gammaf_small(x);
    if (g.hi < 0.0f) {
        g.hi = -g.hi;
        g.lo = -g.lo;
    }
    l = __mica_logf_k(g.hi, g.lo);
    return l.hi + l.lo;
}
