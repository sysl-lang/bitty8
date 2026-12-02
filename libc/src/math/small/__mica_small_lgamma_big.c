/* __mica_small_lgamma_big: log Γ(x) · sc as a pair for x >= 3, sc 1 or a power of two that keeps the
   product finite: Stirling's series (x - 1/2) log x - x + log(2π)/2 + S(1/x^2)/x, (x - 1/2) log x a
   pair from __mica_small_ylogx, the constant a pair, and S a minimax polynomial of degree 11 fitted for
   this library (absolute error 2^-59.7 in log Γ) (docs/libc.md § The small math tier). */
#include "__math.h"

#define C_HI 0x1.d67f1c864beb5p-1
#define C_LO -0x1.65b5a1b7ff5dfp-55

static const double S[12] = {
    0x1.5555555555550p-4, -0x1.6c16c16bf2d86p-9, 0x1.a01a010cc8258p-11, -0x1.381339b611810p-11,
    0x1.b93dfcd5de89dp-11, -0x1.f4e79b040bc2bp-10, 0x1.96789daa1a245p-8, -0x1.989ac8828c2a3p-6,
    0x1.a4096eac85bdcp-4, -0x1.686c93c616e11p-2, 0x1.a2f8d9a07cd7bp-1, -0x1.d713894408f8bp-1
};

struct __mica_dd __mica_small_lgamma_big(double x, double sc)
{
    struct __mica_dd p, r;
    double h, e, e2, s = 1 / x;

    p = __mica_small_ylogx(x, (x - 0.5) * sc);
    __MICA_TWO_SUM(h, e, p.hi, -x * sc);
    __MICA_TWO_SUM(h, e2, h, C_HI * sc);
    __MICA_FAST_TWO_SUM(r.hi, r.lo, h, ((p.lo + e) + e2) + (C_LO + s * __mica_poly(s * s, S, 12)) * sc);
    return r;
}
