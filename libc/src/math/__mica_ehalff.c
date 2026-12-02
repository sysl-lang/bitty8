/* __mica_ehalff: e^a/2 + sign · e^-a/2 for 2^-12 <= a <= 89.5, rounded once: e^a from __mica_expf_k as a
   pair, e^-a = sign/e^a a pair too (__mica_div_ff), so sinh's cancellation near 0.5 costs nothing;
   past 10.5, where e^-a is below 2^-30 of the result, e^a/2 alone, scaled once, overflowing with
   ERANGE (docs/libc.md § The float forms). */
#include "__math.h"

float __mica_ehalff(float a, float sign)
{
    union __mica_fbits p;
    struct __mica_ff y, f;
    float s, e;
    int n;

    y = __mica_expf_k(a, 0.0f, &n);
    if (a > 10.5f)
        return __mica_scaledf(y.hi, y.lo, n - 1, 1);
    p.u = (unsigned long)(n + 127) << 23;
    y.hi *= p.f;
    y.lo *= p.f;
    f = __mica_div_ff(sign, 0.0f, y.hi, y.lo);
    __MICA_FTWO_SUM(s, e, y.hi, f.hi);
    return (s + (e + y.lo + f.lo)) * 0.5f;
}
