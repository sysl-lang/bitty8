/* __mica_erfcf_k: erfc(x) = (hi + lo) · 2^n for 0.5 <= x <= 10.1: e^-x^2 g(x), with e^-x^2 from the exact
   pair x^2 by __mica_expf_k and g(x) = erfc(x) e^(x^2) = t Q(t), t = 1/(1 + x/2) a pair (1 + x/2 exact
   as a pair, the quotient by __mica_div_ff). Q is a polynomial of degree 10 in v = t - 31/64, fitted for
   this library by the Remez algorithm to 2^-32.7 of g over the whole range: its terms from v^3 on are
   summed in float, being a few hundredths of the value, and the last three steps of Horner's rule
   are pairs with the coefficients c0, c1 and c2 as pairs, since Q is the bulk of the value; t Q and
   the product with e^-x^2 are pairs too (docs/libc.md § The float forms). */
#include "__math.h"

static const float R[8] = {
    0x1.40074ep-3f, -0x1.4f1d04p-3f, -0x1.cd72f8p-4f, 0x1.7a59d2p-4f, 0x1.07d7dcp-4f, -0x1.4bc69p-4f,
    -0x1.9948a4p-6f, 0x1.00d6ap-4f,
};

static const float C[6] = {
    0x1.0018f4p-1f, -0x1.0abe32p-26f, 0x1.56f06cp-1f, 0x1.c2651p-27f, 0x1.1a8ddp-1f, 0x1.54c312p-26f,
};

struct __mica_ff __mica_erfcf_k(float x, int *n)
{
    struct __mica_ff e, t, p;
    float h, l, vh, vl, q;
    int i;

    p = __mica_mul_ff(x, x);
    e = __mica_expf_k(-p.hi, -p.lo, n);
    __MICA_FTWO_SUM(h, l, 1.0f, 0.5f * x);
    t = __mica_div_ff(1.0f, 0.0f, h, l);
    __MICA_FTWO_SUM(vh, vl, t.hi, -0.484375f);
    vl += t.lo;
    q = R[7];
    for (i = 6; i >= 0; i--)
        q = R[i] + vh * q;
    __MICA_FTWO_SUM(h, l, C[4], vh * q);
    l += C[5];
    for (i = 2; i >= 0; i -= 2) {
        p = __mica_mul_ff(vh, h);
        p.lo += vh * l + vl * h;
        __MICA_FTWO_SUM(h, l, C[i], p.hi);
        l += C[i + 1] + p.lo;
    }
    p = __mica_mul_ff(t.hi, h);
    p.lo += t.hi * l + t.lo * h;
    t = __mica_mul_ff(e.hi, p.hi);
    t.lo += e.hi * p.lo + e.lo * p.hi;
    return t;
}
