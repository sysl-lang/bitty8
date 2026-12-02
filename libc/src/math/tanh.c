/* tanh (C99 §7.12.5.6, F.9.2.6): for |x| < 0.55, x + x^3 T(x^2), T a minimax polynomial of degree 10
   (error under 2^-60 relative); to 22, 1 - 2/(e^2|x| + 1) with e^2|x| a pair from __mica_expk and the
   quotient a pair (__mica_div_dd), summed with 1 exactly before the one rounding; beyond, ±1. ±0 and a
   tiny x are themselves, ±∞ ±1 (docs/libc.md § Transcendental functions). */
#include <math.h>
#include "__math.h"

static const double TH[11] = {
    -0x1.555555555554fp-2, 0x1.1111111110789p-3, -0x1.ba1ba1b97bf05p-5,
    0x1.664f485900cffp-6, -0x1.226e2f03a9531p-7, 0x1.d6d2989a89adep-9,
    -0x1.7d8faa3a37c9fp-10, 0x1.34824cc606bf8p-11, -0x1.e961ac95b9676p-13,
    0x1.5d4d12b75b4a3p-14, -0x1.46b577729ccbap-16
};

double tanh(double x)
{
    struct __mica_dd y, n, d, q;
    double a, z, s, e, r;
    int k;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-27)
        return __mica_tiny(x);
    if (a < 0.55) {
        z = a * a;
        r = a + a * z * __mica_poly(z, TH, 11);
    } else if (a < 22) {
        y = __mica_expk(2 * a, 0, &k);
        __MICA_TWO_SUM(d.hi, d.lo, __mica_scale2(y.hi, k), 1.0);
        d.lo += __mica_scale2(y.lo, k);
        n.hi = 2;
        n.lo = 0;
        q = __mica_div_dd(n, d);
        __MICA_TWO_SUM(s, e, 1.0, -q.hi);
        r = s + (e - q.lo);
    } else {
        r = 1;
    }
    return x < 0 ? -r : r;
}
