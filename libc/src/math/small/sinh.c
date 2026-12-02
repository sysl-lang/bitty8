/* sinh, small tier (C99 §7.12.5.5, F.9.2.5): for |x| < 1, x + x^3 S(x^2), S a minimax polynomial of
   degree 6 fitted for this library (relative error 2^-61.2); to 22, (e - 1/e)/2 with e = e^|x| from
   __mica_small_expk; beyond, e^|x|/2 scaled once, which overflows (ERANGE) past 710.4758600739440.
   ±0, ±∞ and a tiny x are themselves (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

static const double S[7] = {
    0x1.5555555555556p-3, 0x1.1111111111004p-7, 0x1.a01a01a03b4ebp-13, 0x1.71de3a372b170p-19,
    0x1.ae647348932c3p-26, 0x1.61159a1fba003p-33, 0x1.b634460b4b67fp-41
};

double sinh(double x)
{
    double a, z, e, r;
    int n;

    if (x != x || x == HUGE_VAL || x == -HUGE_VAL)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-27)
        return __mica_tiny(x);
    if (a < 1) {
        z = a * a;
        r = a + a * z * __mica_poly(z, S, 7);
    } else if (a > 710.4758600739440) {
        errno = ERANGE;
        r = HUGE_VAL;
    } else {
        e = 1 + __mica_small_expk(a, 0, &n);
        if (a < 22) {
            e = __mica_scale2(e, n);
            r = 0.5 * (e - 1 / e);
        } else {
            r = __mica_small_scaled(e, n - 1, 1);
        }
    }
    return x < 0 ? -r : r;
}
