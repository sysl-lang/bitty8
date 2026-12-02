/* __mica_sinf_k: sin(rh + rl) for |r| <= π/4 as a pair: rh, and rl (1 - z/2) + rh z S(z) with z = rh^2
   and S a minimax polynomial of degree 3 in z, fitted for this library by the Remez algorithm to
   2^-29.3 of sin r. */
#include "__math.h"

#define S3 -0x1.555556p-3f
#define S5 0x1.111256p-7f
#define S7 -0x1.a14db6p-13f
#define S9 0x1.bb3966p-19f

struct __mica_ff __mica_sinf_k(float rh, float rl)
{
    struct __mica_ff s;
    float z = rh * rh;

    s.hi = rh;
    s.lo = (rl - 0.5f * z * rl) + rh * z * (S3 + z * (S5 + z * (S7 + z * S9)));
    return s;
}
