/* tanh, small tier (C99 §7.12.5.6, F.9.2.6): for |x| < 0.55, x + x^3 T(x^2), T a minimax polynomial of
   degree 10 fitted for this library (relative error 2^-60.4); to 22, E/(E + 2) with E = e^2|x| - 1 by
   expm1; beyond, ±1. ±0 and a tiny x are themselves, ±∞ ±1 (docs/libc.md § The small math tier). */
#include <math.h>
#include "__math.h"

static const double T[11] = {
    -0x1.5555555555552p-2, 0x1.1111111110a68p-3, -0x1.ba1ba1b99d628p-5, 0x1.664f485f5e30cp-6,
    -0x1.226e2fbc1aac4p-7, 0x1.d6d2b300abcdep-9, -0x1.7d90e38392035p-10, 0x1.348babf696255p-11,
    -0x1.e9baf616437cap-13, 0x1.5e3d6c820e97ap-14, -0x1.48e3a00071f8ap-16
};

double tanh(double x)
{
    double a, z, r;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-27)
        return __mica_tiny(x);
    if (a < 0.55) {
        z = a * a;
        r = a + a * z * __mica_poly(z, T, 11);
    } else if (a < 22) {
        z = expm1(2 * a);
        r = z / (z + 2);
    } else {
        r = 1;
    }
    return x < 0 ? -r : r;
}
