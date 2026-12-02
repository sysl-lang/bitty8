/* sinf (C99 §7.12.4.6, F.9.1.6): |x| reduced by __mica_rem_pio2f to r in [-π/4, π/4] and the quadrant
   q, then ±sin r or ±cos r by the kernels, the pair rounded once. ±0 is ±0, a tiny x itself (a
   subnormal one with ERANGE); ±∞ is a NaN with EDOM (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float sinf(float x)
{
    struct __mica_ff r;
    float ax = x < 0.0f ? -x : x;
    int q = 0;

    if (x != x)
        return x + x;
    if (ax == HUGE_VALF) {
        errno = EDOM;
        return NAN;
    }
    if (ax < 0x1p-12f)
        return __mica_tinyf(x);
    r.hi = ax;
    r.lo = 0.0f;
    if (ax > 0x1.921fb6p-1f)
        q = __mica_rem_pio2f(ax, &r);
    r = q & 1 ? __mica_cosf_k(r.hi, r.lo) : __mica_sinf_k(r.hi, r.lo);
    ax = r.hi + r.lo;
    return (q & 2) == (x < 0.0f) * 2 ? ax : -ax;
}
