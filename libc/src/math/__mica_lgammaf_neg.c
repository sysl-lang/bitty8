/* __mica_lgammaf_neg: log |Γ(x)| as a pair for -2^23 < x <= -8 not an integer, by the reflection formula
   |Γ(x)| = π / (|x| |sin π x| Γ(|x|)): |sin π x| from the fraction of |x|, exact, folded to g in (0, 1/2]
   and taken as sin(π g) or, past 1/4, cos(π (1/2 - g)) by the kernels with π g a pair; the product
   |x| |sin π x| a pair and its logarithm __mica_logf_k's, and log Γ(|x|) __mica_lgammaf_big's
   (docs/libc.md § The float forms). */
#include "__math.h"

#define PI_HI 0x1.921fb6p+1f
#define PI_LO -0x1.777a5cp-24f
#define LNPI_HI 0x1.250d04p+0f
#define LNPI_LO 0x1.1cf438p-25f

struct __mica_ff __mica_lgammaf_neg(float x)
{
    struct __mica_ff r, s, l, b;
    float a = -x, g, h, e;

    g = a - __mica_integralf(a, 0);
    if (g > 0.5f)
        g = 1.0f - g;
    h = g > 0.25f ? 0.5f - g : g;
    r = __mica_mul_ff(h, PI_HI);
    r.lo += h * PI_LO;
    s = g > 0.25f ? __mica_cosf_k(r.hi, r.lo) : __mica_sinf_k(r.hi, r.lo);
    __MICA_FFAST_TWO_SUM(s.hi, s.lo, s.hi, s.lo);
    r = __mica_mul_ff(a, s.hi);
    r.lo += a * s.lo;
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, r.hi, r.lo);
    l = __mica_logf_k(r.hi, r.lo);
    b = __mica_lgammaf_big(a);
    __MICA_FTWO_SUM(h, e, LNPI_HI, -l.hi);
    e += LNPI_LO - l.lo;
    __MICA_FTWO_SUM(r.hi, r.lo, h, -b.hi);
    r.lo += e - b.lo;
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, r.hi, r.lo);
    return r;
}
