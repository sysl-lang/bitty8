/* __mica_sin_k: sin(rh + rl) as a pair for |rh| <= π/4: rh + rh^3 S(rh^2) + rl (1 - rh^2/2), S a
   minimax polynomial of degree 5 in rh^2 (error under 2^-58 relative) (docs/libc.md
   § Transcendental functions). */
#include "__math.h"

static const double SS[6] = {
    -0x1.5555555555549p-3, 0x1.111111110f8a5p-7, -0x1.a01a019c15e58p-13,
    0x1.71de357ae1eddp-19, -0x1.ae5e686a0d808p-26, 0x1.5d939357cfa75p-33
};

struct __mica_dd __mica_sin_k(double rh, double rl)
{
    struct __mica_dd s;
    double z = rh * rh;

    __MICA_FAST_TWO_SUM(s.hi, s.lo, rh, z * rh * __mica_poly(z, SS, 6) + rl * (1 - 0.5 * z));
    return s;
}
