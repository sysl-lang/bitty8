/* __mica_cosf_k: cos(rh + rl) for |r| <= π/4 as a pair: 1 - r^2/2 + r^4 C(r^2), the half square of rh's
   top 12 bits w exact, hi = 1 - w and the rounding's error found exactly, the rest of r^2/2 — the
   square's low part and rh rl — and r^4 C(r^2) in lo; C is a minimax polynomial of degree 2, fitted
   for this library by the Remez algorithm to 2^-31.6 of cos r. */
#include "__math.h"

#define C4 0x1.555554p-5f
#define C6 -0x1.6c114ep-10f
#define C8 0x1.9b305cp-16f

struct __mica_ff __mica_cosf_k(float rh, float rl)
{
    struct __mica_ff c;
    float r1, w, z;

    __MICA_HI12(r1, rh);
    w = 0.5f * r1 * r1;
    z = rh * rh;
    c.hi = 1.0f - w;
    c.lo = (((1.0f - c.hi) - w) - 0.5f * (rh - r1) * (rh + r1)) - rh * rl + z * z * (C4 + z * (C6 + z * C8));
    return c;
}
