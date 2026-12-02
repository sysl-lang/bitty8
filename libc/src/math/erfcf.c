/* erfcf (C99 §7.12.8.2, F.9.5.2): below 0.5 in magnitude, 1 - x - x R(x^2) (__mica_erff_k) with 1 - x
   summed exactly; from 0.5, erfc x = e^-x^2 g(x) by __mica_erfcf_k, scaled once, so it underflows into
   the subnormals and to 0 past 10.0546 with ERANGE; from -0.5, 2 - erfc |x| summed exactly, and 2
   below -3.9. erfc(+∞) is +0 and erfc(-∞) 2 (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float erfcf(float x)
{
    union __mica_fbits p;
    struct __mica_ff r;
    float s, e;
    int n;

    if (x != x)
        return x + x;
    if (x < 0.5f && x > -0.5f) {
        __MICA_FTWO_SUM(s, e, 1.0f, -x);
        return s + (e - __mica_erff_k(x));
    }
    if (x > 10.1f) {
        if (x != HUGE_VALF)
            errno = ERANGE;
        return 0.0f;
    }
    if (x > 0.0f) {
        r = __mica_erfcf_k(x, &n);
        return __mica_scaledf(r.hi, r.lo, n, 1);
    }
    if (x < -3.9f)
        return 2.0f;
    r = __mica_erfcf_k(-x, &n);
    p.u = (unsigned long)(n + 127) << 23;
    __MICA_FTWO_SUM(s, e, 2.0f, -r.hi * p.f);
    return s + (e - r.lo * p.f);
}
