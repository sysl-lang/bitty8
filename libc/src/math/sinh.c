/* sinh (C99 §7.12.5.5, F.9.2.5): for |x| < 0.5, x + x^3 S(x^2), S a minimax polynomial of degree 5
   (error under 2^-64 relative); to 22 by __mica_ehalf; beyond, e^|x|/2 from __mica_expk, scaled once, which
   overflows (ERANGE) past 710.4758600739440. ±0, ±∞ and a tiny x are themselves (docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

static const double SH[6] = {
    0x1.5555555555555p-3, 0x1.1111111111259p-7, 0x1.a01a019fb205fp-13,
    0x1.71de3b43f1726p-19, 0x1.ae623cb2c17fap-26, 0x1.635d02416c24dp-33
};

double sinh(double x)
{
    struct __mica_dd y;
    double a, z, r;
    int n;

    if (x != x || x == HUGE_VAL || x == -HUGE_VAL)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-27)
        return __mica_tiny(x);
    if (a < 0.5) {
        z = a * a;
        r = a + a * z * __mica_poly(z, SH, 6);
    } else if (a < 22) {
        r = __mica_ehalf(a, -1);
    } else if (a > 710.4758600739440) {
        errno = ERANGE;
        r = HUGE_VAL;
    } else {
        y = __mica_expk(a, 0, &n);
        r = __mica_scaled(y.hi, n - 1, 1);
    }
    return x < 0 ? -r : r;
}
