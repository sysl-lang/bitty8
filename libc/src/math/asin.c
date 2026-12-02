/* asin (C99 §7.12.4.2, F.9.1.2): for |x| <= 1/2, x + __mica_asin_k(x, x^2); beyond, asin |x| = π/2 - 2 asin s with s = sqrt((1 - |x|)/2), s a pair
   (__mica_sqrt_dd) and s^2 = (1 - |x|)/2 exact, the difference from π/2 summed exactly before the one
   rounding. ±0 is ±0, a tiny x itself; |x| > 1 is a NaN with EDOM (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54

double asin(double x)
{
    union __mica_dbits v;
    struct __mica_dd s;
    double a, w, e, t, r;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a > 1) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (a < 0x1p-27)
        return __mica_tiny(x);
    if (a <= 0.5) {
        r = a + __mica_asin_k(a, a * a);
    } else {
        w = (1 - a) * 0.5;
        s = __mica_sqrt_dd(w);
        __MICA_TWO_SUM(t, e, PIO2_HI, -2 * s.hi);
        r = t + (e + (PIO2_LO - 2 * (s.lo + __mica_asin_k(s.hi, w))));
    }
    return x < 0 ? -r : r;
}
