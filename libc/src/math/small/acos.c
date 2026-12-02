/* acos, small tier (C99 §7.12.4.1, F.9.1.1): for |x| <= 1/2, π/2 - x - __mica_small_asin_k; beyond, from
   s = sqrt((1 - |x|)/2) as f + c (asin.c), 2 asin s for x > 0 and π - 2 asin s for x < 0, π - 2f exact.
   acos 1 is +0; |x| > 1 is a NaN with EDOM (docs/libc.md § The small math tier). */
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
    double a, w, s, f, c;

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
        return PIO2_HI - (x + (__mica_small_asin_k(x, x * x) - PIO2_LO));
    }
    w = (1 - a) * 0.5;
    s = w == 0 ? 0 : __mica_small_sqrt(w);
    __MICA_HI21(f, s);
    c = (w == 0 ? 0 : (w - f * f) / (s + f)) + __mica_small_asin_k(s, w);
    if (x > 0)
        return 2 * f + 2 * c;
    return (PI_HI - 2 * f) - (2 * c - PI_LO);
}
