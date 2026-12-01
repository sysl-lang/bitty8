/* __b8_lgamma_neg: log |Γ(x)| as a pair for x <= -8 not an integer, above -2^52 (docs/libc.md
   § Transcendental functions), by the reflection formula Γ(x) Γ(1 - x) = π / sin(π x) with
   Γ(1 - x) = -x Γ(-x): log π - log |x sin(π x)| - log Γ(-x), the sine from __b8_sinpi, its product with
   x and every logarithm pairs. */
#include "__math.h"

#define LNPI_HI 0x1.250d048e7a1bdp+0
#define LNPI_LO 0x1.7abf2ad8d5088p-57

struct __b8_dd __b8_lgamma_neg(double x)
{
    struct __b8_dd s, p, l, g, r;
    double a = -x, h, e, s2, e2;

    s = __b8_sinpi(x);
    p = __b8_mul_dd(s.hi, a);
    __B8_FAST_TWO_SUM(p.hi, p.lo, p.hi, p.lo + s.lo * a);
    l = __b8_log_dd(p.hi, p.lo);
    g = __b8_lgamma_big(a);
    __B8_TWO_SUM(h, e, LNPI_HI, -l.hi);
    __B8_TWO_SUM(s2, e2, h, -g.hi);
    __B8_FAST_TWO_SUM(r.hi, r.lo, s2, ((e + e2) + (LNPI_LO - l.lo)) - g.lo);
    return r;
}
