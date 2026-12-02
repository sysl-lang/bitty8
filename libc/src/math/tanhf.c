/* tanhf (C99 §7.12.5.6, F.9.2.6): for |x| < 0.25, x + x^3 T(x^2), T a minimax polynomial of degree 3
   fitted for this library by the Remez algorithm to 2^-31.4 of the result; to 9.1, 1 - 2/(e^2|x| + 1)
   with e^2|x| a pair from __mica_expf_k and the quotient a pair (__mica_div_ff), summed with 1 exactly
   before the one rounding; beyond, ±1. ±0 and a tiny x are themselves, a subnormal one with ERANGE,
   ±∞ ±1 (docs/libc.md § The float forms). */
#include <math.h>
#include "__math.h"

float tanhf(float x)
{
    union __mica_fbits p;
    struct __mica_ff y, q;
    float a = x < 0.0f ? -x : x, z, s, e;
    int n;

    if (x != x)
        return x + x;
    if (a < 0x1p-12f)
        return __mica_tinyf(x);
    if (a < 0.25f) {
        z = x * x;
        return x + x * z * (-0x1.555556p-2f + z * (0x1.111298p-3f + z * (-0x1.bad3fep-5f + z * 0x1.6954a6p-6f)));
    }
    if (a > 9.1f) {
        a = 1.0f;
    } else {
        y = __mica_expf_k(2.0f * a, 0.0f, &n);
        p.u = (unsigned long)(n + 127) << 23;
        __MICA_FTWO_SUM(s, e, y.hi * p.f, 1.0f);
        q = __mica_div_ff(2.0f, 0.0f, s, e + y.lo * p.f);
        __MICA_FTWO_SUM(s, e, 1.0f, -q.hi);
        a = s + (e - q.lo);
    }
    return x < 0.0f ? -a : a;
}
