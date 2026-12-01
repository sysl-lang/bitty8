/* __b8_cos_k: cos(rh + rl) as a pair for |rh| <= π/4: 1 - rh^2/2 + rh^4 C(rh^2) - rh rl, C a minimax
   polynomial of degree 5 in rh^2 (error under 2^-64). rh^2/2 is split so its top part is exact and
   1 - that part's rounding error is recovered exactly (docs/libc.md § Transcendental functions). */
#include "__math.h"

static const double SC[6] = {
    0x1.555555555554cp-5, -0x1.6c16c16c1521ep-10, 0x1.a01a019cbf38cp-16,
    -0x1.27e4f8128f309p-22, 0x1.1ee9f13305c3bp-29, -0x1.8fb11e8c36250p-37
};

struct __b8_dd __b8_cos_k(double rh, double rl)
{
    struct __b8_dd c;
    double h, l, hz, w, z = rh * rh;

    __B8_HI21(h, rh);
    l = rh - h;
    hz = 0.5 * (h * h);
    w = 1 - hz;
    __B8_FAST_TWO_SUM(c.hi, c.lo, w,
                      ((1 - w) - hz) + ((z * z * __b8_poly(z, SC, 6) - (h * l + 0.5 * (l * l))) - rh * rl));
    return c;
}
