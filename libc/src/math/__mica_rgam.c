/* __mica_rgam: 1/Γ(1 + t) as a pair for |t| <= 1/2 (docs/libc.md § Transcendental functions). 1/Γ is
   entire, and 1/Γ(1 + t) = 1 + γ t + c2 t^2 + t^3 Q(t), c2 = (γ^2 - π^2/6)/2; γ t and c2 t^2 are pairs
   (γ and c2 as pairs, the products exact), Q is a minimax polynomial of degree 13 (error under
   2^-58 relative to t), so the difference from 1 — the whole of log Γ near 1 and 2 — keeps its
   precision. */
#include "__math.h"

#define EG_HI 0x1.2788cfc6fb619p-1
#define EG_LO -0x1.6cb90701fbfabp-58
#define RC2_HI -0x1.4fcf4026afa2ep-1
#define RC2_LO 0x1.8a3db7a90c42ap-56

static const double RG[14] = {
    -0x1.5815e8fa27064p-5, 0x1.5512320b43fbep-3, -0x1.59af103c33537p-5,
    -0x1.3b4af28483f20p-7, 0x1.d919c52732e83p-8, -0x1.317112ce20b6bp-10,
    -0x1.c364fce1b6de0p-13, 0x1.0c8a78bc658cap-13, -0x1.51cef72900b05p-16,
    -0x1.4face43b2a8f6p-20, 0x1.30456ea258b08p-20, -0x1.b9a942561fae5p-23,
    0x1.53d3914d34bebp-28, 0x1.5dde0b7817021p-28
};

struct __mica_dd __mica_rgam(double t)
{
    struct __mica_dd g, t2, c, r;
    double s, e, h, e2;

    g = __mica_mul_dd(t, EG_HI);
    g.lo += t * EG_LO;
    t2 = __mica_mul_dd(t, t);
    c = __mica_mul_dd(t2.hi, RC2_HI);
    c.lo += t2.lo * RC2_HI + t2.hi * RC2_LO;
    __MICA_TWO_SUM(s, e, g.hi, c.hi);
    __MICA_TWO_SUM(h, e2, 1.0, s);
    __MICA_FAST_TWO_SUM(r.hi, r.lo, h, ((e + e2) + (g.lo + c.lo)) + t * t2.hi * __mica_poly(t, RG, 14));
    return r;
}
