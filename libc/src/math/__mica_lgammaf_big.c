/* __mica_lgammaf_big: log Γ(x) as a pair for 8 <= x < 2^40, by Stirling's series: (x - 1/2) log x - x +
   log(2π)/2 + R(x), every term a pair — log x from __mica_logf_k, x - 1/2 summed exactly — and the
   remainder R(x) = S(1/x^2)/x, S a polynomial of degree 2 fitted for this library by the Remez algorithm
   to 2^-36.8 absolutely (docs/libc.md § The float forms). */
#include "__math.h"

#define HL2PI_HI 0x1.d67f1cp-1f
#define HL2PI_LO 0x1.0c97d6p-26f

struct __mica_ff __mica_lgammaf_big(float x)
{
    struct __mica_ff l, p, r;
    float h, e, s;

    l = __mica_logf_k(x, 0.0f);
    __MICA_FTWO_SUM(h, e, x, -0.5f);
    p = __mica_mul_ff(h, l.hi);
    p.lo += h * l.lo + e * l.hi;
    __MICA_FTWO_SUM(r.hi, r.lo, p.hi, -x);
    r.lo += p.lo;
    __MICA_FTWO_SUM(r.hi, e, r.hi, HL2PI_HI);
    s = 1.0f / x;
    r.lo += e + HL2PI_LO + s * (0x1.555556p-4f + s * s * (-0x1.6c113p-9f + s * s * 0x1.96a3d2p-11f));
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, r.hi, r.lo);
    return r;
}
