/* asin, small tier (C99 §7.12.4.2, F.9.1.2): for |x| <= 1/2, x + __mica_small_asin_k; beyond, asin |x|
   = π/2 - 2 asin s with s = sqrt((1 - |x|)/2), s^2 exact: s as f + c, f its top 21 bits and c = (s^2 -
   f^2)/(s + f), so π/2 - 2f is exact and the rest is summed before the one rounding. ±0 is ±0, a tiny
   x itself; |x| > 1 is a NaN with EDOM (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54

double asin(double x)
{
    union __mica_dbits v;
    double a, w, s, f, c, r;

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
        r = a + __mica_small_asin_k(a, a * a);
    } else {
        w = (1 - a) * 0.5;
        s = w == 0 ? 0 : __mica_small_sqrt(w);
        __MICA_HI21(f, s);
        c = w == 0 ? 0 : (w - f * f) / (s + f);
        r = (PIO2_HI - 2 * f) - (2 * (c + __mica_small_asin_k(s, w)) - PIO2_LO);
    }
    return x < 0 ? -r : r;
}
