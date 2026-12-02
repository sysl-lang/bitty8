/* __mica_erfc_core: erfc(a) = result · 2^n for 0.5 <= a < 27.3 (docs/libc.md § Transcendental
   functions), as e^-a^2 f(a)/(a √π) with f(a) = √π a e^(a^2) erfc(a), which lies in [0.55, 1]: e^-a^2
   from __mica_expk on the exact pair a^2, and f, for a < 1.25, as f(0.875) + t D(t), t = a - 0.875 and D
   a minimax polynomial of degree 15 (error under 2^-57); beyond, as 1 + s F(s), s = 1/a^2 and F a
   minimax rational function of degrees 7/7 on [1.25, 2.5] and on [2.5, 28] (errors in f under 2^-59
   and 2^-62), fitted by the linearized Remez algorithm. The small part of f carries its rounding
   error scaled down, the products and the quotient are pairs, and only the caller rounds. */
#include "__math.h"

#define ERFFC_HI 0x1.70b0e19a9c7b7p-1
#define ERFFC_LO -0x1.f369afa6d71e2p-57
#define SQPI_HI 0x1.c5bf891b4ef6bp+0
#define SQPI_LO -0x1.618f13eb7ca89p-54

static const double ERFF[16] = {
    0x1.5523f4b564ca2p-2, -0x1.12bd0376d5e17p-2, 0x1.69c0bab57ac2bp-3,
    -0x1.a01a1088c44eap-4, 0x1.b03c03718ebe0p-5, -0x1.9da04ba55619bp-6,
    0x1.717fded02cdefp-7, -0x1.370f406e2b31bp-8, 0x1.f1104a410e393p-10,
    -0x1.7b05bf26ca71cp-11, 0x1.150f44f0c9fa7p-12, -0x1.85b2406f9d604p-14,
    0x1.081555484ef02p-15, -0x1.5b03e2bb896b0p-17, 0x1.d41df2a3c6341p-19,
    -0x1.1f03a24be81b5p-20
};

/* F's numerator and denominator on [1.25, 2.5], then on [2.5, 28]. */
static const double ERFCP[2][8] = {
    {-0x1.fffffe4a18bb5p-2, -0x1.2cfb1ff126b83p+3, -0x1.e5a394aaa0ec3p+5, -0x1.4da1956d3218dp+7,
     -0x1.8ba8504fda14ap+7, -0x1.6c02f6a013d07p+6, -0x1.794098e696fc2p+3, -0x1.77c201b1e6111p-5},
    {-0x1.ffffffffffffbp-2, -0x1.212a13188958fp+4, -0x1.db31f9e438af9p+7, -0x1.638ceda2846e7p+10,
     -0x1.ef13d3de28c09p+11, -0x1.2247b1dbecfebp+12, -0x1.a49427376ed41p+10, -0x1.de3849c9ef07cp+4}
};
static const double ERFCQ[2][8] = {
    {0x1.0000000000000p+0, 0x1.44fb1bc1ec88fp+4, 0x1.2840f41813317p+7, 0x1.ecc65f90e1f78p+8,
     0x1.897a2a5e222dfp+9, 0x1.23305c8fcd473p+9, 0x1.5f198d4f3ed32p+7, 0x1.e8254ea00575cp+3},
    {0x1.0000000000000p+0, 0x1.2d2a13188953dp+5, 0x1.07f4eebc69ae7p+9, 0x1.b687500aa5cb0p+11,
     0x1.6bb7883c17f61p+13, 0x1.22f72497fa533p+14, 0x1.8ad2bbb8be41ep+13, 0x1.4190818b68d95p+11}
};

struct __mica_dd __mica_erfc_core(double a, int *n)
{
    struct __mica_dd sq, y, f, g, x;
    double s, t;
    int i;

    sq = __mica_mul_dd(a, a);
    y = __mica_expk(-sq.hi, -sq.lo, n);
    if (a < 1.25) {
        t = a - 0.875;
        __MICA_FAST_TWO_SUM(f.hi, f.lo, ERFFC_HI, t * __mica_poly(t, ERFF, 16) + ERFFC_LO);
    } else {
        s = 1 / (a * a);
        i = a >= 2.5;
        __MICA_FAST_TWO_SUM(f.hi, f.lo, 1.0, s * (__mica_poly(s, ERFCP[i], 8) / __mica_poly(s, ERFCQ[i], 8)));
    }
    g = __mica_mul_dd(y.hi, f.hi);
    __MICA_FAST_TWO_SUM(g.hi, g.lo, g.hi, g.lo + (y.hi * f.lo + y.lo * f.hi));
    x = __mica_mul_dd(a, SQPI_HI);
    x.lo += a * SQPI_LO;
    return __mica_div_dd(g, x);
}
