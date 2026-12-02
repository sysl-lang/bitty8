/* acos (C99 §7.12.4.1, F.9.1.1): for |x| <= 1/2, π/2 - x - __mica_asin_k(x, x^2), the difference from
   π/2 summed exactly; for x > 1/2, 2 asin s and for x < -1/2, π - 2 asin s, with s = sqrt((1 - |x|)/2)
   a pair (__mica_sqrt_dd). acos 1 is +0; |x| > 1 is a NaN with EDOM (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PI_HI 0x1.921fb54442d18p+1
#define PI_LO 0x1.1a62633145c07p-53
#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54

double acos(double x)
{
    union __mica_dbits v;
    struct __mica_dd s;
    double a, w, p, t, e;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a > 1) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (a <= 0.5) {
        if (a < 0x1p-57)
            return PIO2_HI;
        __MICA_TWO_SUM(t, e, PIO2_HI, -x);
        return t + (e + (PIO2_LO - __mica_asin_k(x, x * x)));
    }
    w = (1 - a) * 0.5;
    s = __mica_sqrt_dd(w);
    p = __mica_asin_k(s.hi, w);
    if (x > 0)
        return 2 * s.hi + 2 * (s.lo + p);
    __MICA_TWO_SUM(t, e, PI_HI, -2 * s.hi);
    return t + (e + (PI_LO - 2 * (s.lo + p)));
}
