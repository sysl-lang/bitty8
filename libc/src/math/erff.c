/* erff (C99 §7.12.8.1, F.9.5.1): below 0.5 in magnitude, x + x R(x^2) (__mica_erff_k), a tiny x scaled
   up first so the product keeps its bits; to 4, 1 - erfc |x| with erfc a pair from __mica_erfcf_k,
   summed exactly before the one rounding; beyond, ±1. ±0 is ±0, a subnormal result sets ERANGE, ±∞
   is ±1 (docs/libc.md § The float forms). */
#include <math.h>
#include "__math.h"

float erff(float x)
{
    union __mica_fbits p;
    struct __mica_ff r;
    float a = x < 0.0f ? -x : x, s, e;
    int n;

    if (x != x || x == 0.0f)
        return x + x;
    if (a < 0x1p-100f) {
        s = x * 0x1p64f;
        return __mica_scaledf(s, s * 0x1.06eba8p-3f, -64, 1);
    }
    if (a < 0.5f)
        return x + __mica_erff_k(x);
    if (a >= 4.0f) {
        a = 1.0f;
    } else {
        r = __mica_erfcf_k(a, &n);
        p.u = (unsigned long)(n + 127) << 23;
        __MICA_FTWO_SUM(s, e, 1.0f, -r.hi * p.f);
        a = s + (e - r.lo * p.f);
    }
    return x < 0.0f ? -a : a;
}
