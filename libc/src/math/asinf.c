/* asinf (C99 §7.12.4.2, F.9.1.2): for |x| <= 1/2, x + __mica_asinf_k(x, x^2); beyond, asin |x| =
   π/2 - 2 asin s with s = sqrt((1 - |x|)/2), s a pair (__mica_sqrt_ff) and s^2 = (1 - |x|)/2 exact,
   the difference from π/2 summed exactly before the one rounding. ±0 is ±0, a tiny x itself (a
   subnormal one with ERANGE); |x| > 1 is a NaN with EDOM (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO2_HI 0x1.921fb6p+0f
#define PIO2_LO -0x1.777a5cp-25f

float asinf(float x)
{
    struct __mica_ff s;
    float a = x < 0.0f ? -x : x, w, t, e;

    if (x != x)
        return x + x;
    if (a > 1.0f) {
        errno = EDOM;
        return NAN;
    }
    if (a < 0x1p-12f)
        return __mica_tinyf(x);
    if (a <= 0.5f) {
        a += __mica_asinf_k(a, a * a);
    } else {
        w = (1.0f - a) * 0.5f;
        s = __mica_sqrt_ff(w, 0.0f);
        __MICA_FTWO_SUM(t, e, PIO2_HI, -2.0f * s.hi);
        a = t + (e + (PIO2_LO - 2.0f * (s.lo + __mica_asinf_k(s.hi, w))));
    }
    return x < 0.0f ? -a : a;
}
