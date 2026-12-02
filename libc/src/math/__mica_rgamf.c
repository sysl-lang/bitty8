/* __mica_rgamf: 1/Γ(1 + t) - 1 as a pair for |t| <= 1/2: 1/Γ is entire, and 1/Γ(1 + t) = 1 + t (γ + t (c2 +
   t P(t))) with γ and c2 its Taylor coefficients as pairs and P a polynomial of degree 7 fitted for
   this library by the Remez algorithm to 2^-31.7 of 1/Γ(1 + t). P's terms from t on are summed in
   float; the last four steps of Horner's rule — P's constant, c2, γ and the final t — are pairs, so the
   result keeps its relative precision near t = 0 and its last bits at |t| = 1/2 (docs/libc.md § The
   float forms). */
#include "__math.h"

/* P's coefficients from t^7 down to t, then P(0), c2 and γ as pairs. */
static const float P[13] = {
    0x1.0acaa2p-13f, -0x1.dd2c4ap-13f, -0x1.3164fp-10f, 0x1.d94544p-8f, -0x1.3b4b12p-7f, -0x1.59af8p-5f,
    0x1.551232p-3f, -0x1.5815e6p-5f, 0.0f, -0x1.4fcf4p-1f, -0x1.357d16p-28f, 0x1.2788dp-1f, -0x1.c824f4p-28f,
};

struct __mica_ff __mica_rgamf(float t)
{
    struct __mica_ff p;
    float h = P[0], l = 0.0f;
    int i;

    for (i = 1; i < 7; i++)
        h = P[i] + t * h;
    for (i = 7; i < 13; i += 2) {
        p = __mica_mul_ff(t, h);
        p.lo += t * l;
        __MICA_FTWO_SUM(h, l, P[i], p.hi);
        l += P[i + 1] + p.lo;
    }
    p = __mica_mul_ff(t, h);
    p.lo += t * l;
    return p;
}
