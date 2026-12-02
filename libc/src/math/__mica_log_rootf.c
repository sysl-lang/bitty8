/* __mica_log_rootf: log(a + sqrt(a^2 + one)) rounded once, one ±1, a >= 2^-12 (and a >= 1 for -1): a^2
   an exact pair, one added exactly, its square root a pair (__mica_sqrt_ff), a added exactly and the
   logarithm of the pair taken by __mica_logf_k, so near 0 and near 1 the small part is kept whole;
   past 2^12, log a + log 2 as pairs (docs/libc.md § The float forms). */
#include "__math.h"

#define LN2_HI 0x1.62e43p-1f
#define LN2_LO -0x1.05c61p-29f

float __mica_log_rootf(float a, float one)
{
    struct __mica_ff p, s;
    float h, l;

    if (a > 0x1p12f) {
        p = __mica_logf_k(a, 0.0f);
        __MICA_FFAST_TWO_SUM(h, l, p.hi, LN2_HI);
        return h + (l + p.lo + LN2_LO);
    }
    p = __mica_mul_ff(a, a);
    __MICA_FTWO_SUM(h, l, p.hi, one);
    s = __mica_sqrt_ff(h, l + p.lo);
    __MICA_FTWO_SUM(h, l, a, s.hi);
    p = __mica_logf_k(h, l + s.lo);
    return p.hi + p.lo;
}
