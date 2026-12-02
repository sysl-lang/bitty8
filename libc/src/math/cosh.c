/* cosh (C99 §7.12.5.4, F.9.2.4): for |x| < 0.5, 1 + x^2/2 + x^4 C(x^2), C a minimax polynomial of
   degree 4 (error under 2^-62), x^2/2's top part exact and 1 + it summed exactly; to 22 by __mica_ehalf;
   beyond, e^|x|/2 scaled once, overflowing (ERANGE) past 710.4758600739440. cosh ±0 is 1 and cosh ±∞
   +∞ (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

static const double CH[5] = {
    0x1.55555555555bcp-5, 0x1.6c16c16bf6259p-10, 0x1.a01a0217fd3e0p-16,
    0x1.27e42efe77d2ap-22, 0x1.20368349aa841p-29
};

double cosh(double x)
{
    struct __mica_dd y;
    double a, z, h, l, s, e;
    int n;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a == HUGE_VAL)
        return a;
    if (a < 0x1p-27)
        return 1;
    if (a < 0.5) {
        __MICA_HI21(h, a);
        l = a - h;
        z = a * a;
        __MICA_TWO_SUM(s, e, 1.0, 0.5 * (h * h));
        return s + (e + ((h * l + 0.5 * (l * l)) + z * z * __mica_poly(z, CH, 5)));
    }
    if (a < 22)
        return __mica_ehalf(a, 1);
    if (a > 710.4758600739440) {
        errno = ERANGE;
        return HUGE_VAL;
    }
    y = __mica_expk(a, 0, &n);
    return __mica_scaled(y.hi, n - 1, 1);
}
