/* erf, small tier (C99 §7.12.8.1, F.9.5.1): below 0.75, x + x E(x^2), E a minimax polynomial of degree
   10 fitted for this library (relative error 2^-56.1), x scaled up first when it is below 2^-1000 so a
   subnormal result rounds once; to 6, 1 - erfc by __mica_small_erfc_k; beyond, ±1. ±0 is ±0, ±∞ ±1
   (docs/libc.md § The small math tier). */
#include <math.h>
#include "__math.h"

static const double E[11] = {
    0x1.06eba8214db69p-3, -0x1.812746b0379e0p-2, 0x1.ce2f21a04246bp-4, -0x1.b82ce31255512p-6,
    0x1.565bcd030c3b3p-8, -0x1.c02db10f9496bp-11, 0x1.f9a2ad4f78e42p-14, -0x1.f4c5b030f0b12p-17,
    0x1.b90c9a952955ap-20, -0x1.5640ba8072f15p-23, 0x1.89dd66c23158bp-27
};

double erf(double x)
{
    double a, r;
    int n;

    if (x != x || x == 0)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-1000) {
        a *= 0x1p64;
        r = __mica_small_scaled(a + a * E[0], -64, 1);
    } else if (a < 0.75) {
        r = a + a * __mica_poly(a * a, E, 11);
    } else if (a < 6) {
        r = __mica_small_erfc_k(a, &n);
        r = 1 - __mica_scale2(r, n);
    } else {
        r = 1;
    }
    return x < 0 ? -r : r;
}
