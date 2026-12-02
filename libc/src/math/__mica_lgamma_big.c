/* __mica_lgamma_big: log Γ(x) as a pair for 8 <= x <= 2^1000 (docs/libc.md § Transcendental functions):
   Stirling's series, (x - 1/2) log x - x + log(2π)/2 + S(1/x^2)/x, the first terms as pairs (log x by
   __mica_log_dd, the product exact) and the series' remainder a minimax polynomial of degree 6 in 1/x^2
   (error under 2^-64), negligible past 2^30. */
#include "__math.h"

#define HL2PI_HI 0x1.d67f1c864beb5p-1
#define HL2PI_LO -0x1.65b5a1b7ff5dfp-55

static const double ST[7] = {
    0x1.5555555555555p-4, -0x1.6c16c16c1088cp-9, 0x1.a01a015cd3d39p-11,
    -0x1.381330c82ceebp-11, 0x1.b920345081f46p-11, -0x1.ee575b35de45ep-10,
    0x1.45fa7c2a1e494p-8
};

struct __mica_dd __mica_lgamma_big(double x)
{
    struct __mica_dd l, p, r;
    double xm = x < 0x1p52 ? x - 0.5 : x, s, e, s2, e2, ser = 0;

    l = __mica_log_dd(x, 0);
    p = __mica_mul_dd(xm, l.hi);
    p.lo += xm * l.lo;
    __MICA_TWO_SUM(s, e, p.hi, -x);
    __MICA_TWO_SUM(s2, e2, s, HL2PI_HI);
    if (x < 0x1p30)
        ser = __mica_poly(1 / (x * x), ST, 7) / x;
    __MICA_FAST_TWO_SUM(r.hi, r.lo, s2, (((p.lo + e) + e2) + HL2PI_LO) + ser);
    return r;
}
