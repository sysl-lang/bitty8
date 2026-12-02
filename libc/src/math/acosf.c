/* acosf (C99 §7.12.4.1, F.9.1.1): for |x| <= 1/2, π/2 - x - __mica_asinf_k(x, x^2), the difference from
   π/2 summed exactly; for x > 1/2, 2 asin s and for x < -1/2, π - 2 asin s, with s = sqrt((1 - |x|)/2)
   a pair (__mica_sqrt_ff). acos 1 is +0; |x| > 1 is a NaN with EDOM (docs/libc.md § The float
   forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PI_HI 0x1.921fb6p+1f
#define PI_LO -0x1.777a5cp-24f
#define PIO2_HI 0x1.921fb6p+0f
#define PIO2_LO -0x1.777a5cp-25f

float acosf(float x)
{
    struct __mica_ff s;
    float a = x < 0.0f ? -x : x, w, p, t, e;

    if (x != x)
        return x + x;
    if (a > 1.0f) {
        errno = EDOM;
        return NAN;
    }
    if (a <= 0.5f) {
        __MICA_FTWO_SUM(t, e, PIO2_HI, -x);
        return t + (e + (PIO2_LO - __mica_asinf_k(x, x * x)));
    }
    w = (1.0f - a) * 0.5f;
    s = __mica_sqrt_ff(w, 0.0f);
    p = 2.0f * (s.lo + __mica_asinf_k(s.hi, w));
    if (x > 0.0f)
        return 2.0f * s.hi + p;
    __MICA_FTWO_SUM(t, e, PI_HI, -2.0f * s.hi);
    return t + (e + (PI_LO - p));
}
