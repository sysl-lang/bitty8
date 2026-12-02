/* __mica_erf_small: erf(a) as a pair for 0 <= a < 0.5 (docs/libc.md § Transcendental functions):
   (2/√π) a with 2/√π as a pair and the product exact (__mica_mul_dd), plus a^3 P(a^2), P a minimax
   polynomial of degree 8 (error under 2^-64 relative). */
#include "__math.h"

#define ERFC0_HI 0x1.20dd750429b6dp+0
#define ERFC0_LO 0x1.1ae3a914fed80p-56

static const double ERFP[9] = {
    -0x1.812746b0379e7p-2, 0x1.ce2f21a042c26p-4, -0x1.b82ce312893fdp-6,
    0x1.565bcd0dae09cp-8, -0x1.c02db34bc681dp-11, 0x1.f9a2de07e13e0p-14,
    -0x1.f4c251b1a7a74p-17, 0x1.b7e5e3cda6792p-20, -0x1.3d04d2d2903fep-23
};

struct __mica_dd __mica_erf_small(double a)
{
    struct __mica_dd p, r;
    double z = a * a;

    p = __mica_mul_dd(a, ERFC0_HI);
    __MICA_FAST_TWO_SUM(r.hi, r.lo, p.hi, p.lo + (a * ERFC0_LO + a * z * __mica_poly(z, ERFP, 9)));
    return r;
}
