/* expm1f: e^x - 1 (C99 §7.12.6.3, F.9.3.3). Below log 2/2 in magnitude x + x^2/2 + x^3 Q(x), Q
   fitted for this library by the Remez algorithm to 2^-29.7 of the result; beyond, e^x = y · 2^n by
   __mica_expf_k and y · 2^n - 1 summed exactly before the one rounding, or, from 2^50, y · 2^n alone.
   ±0 is ±0, a subnormal x itself with ERANGE, -∞ -1, +∞ +∞; past log FLT_MAX ERANGE; below -17.5 the
   result is -1 (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define Q0 0x1.555554p-3f
#define Q1 0x1.5554f2p-5f
#define Q2 0x1.1111ccp-7f
#define Q3 0x1.6d4236p-10f
#define Q4 0x1.9fbd7p-13f

float expm1f(float x)
{
    struct __mica_ff y;
    union __mica_fbits p;
    float s, e;
    int n;

    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x > 89.0f) {
        errno = ERANGE;
        return HUGE_VALF;
    }
    if (x < -17.5f)
        return -1.0f;
    if (x < 0x1p-26f && x > -0x1p-26f)
        return __mica_tinyf(x);
    if (x < 0.34657f && x > -0.34657f) {
        s = x * x;
        return x + (0.5f * s + s * x * (Q0 + x * (Q1 + x * (Q2 + x * (Q3 + x * Q4)))));
    }
    y = __mica_expf_k(x, 0.0f, &n);
    if (n > 50)
        return __mica_scaledf(y.hi, y.lo, n, 1);
    p.u = (unsigned long)(n + 127) << 23;
    __MICA_FTWO_SUM(s, e, y.hi * p.f, -1.0f);
    return s + (e + y.lo * p.f);
}
