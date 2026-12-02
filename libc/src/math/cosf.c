/* cosf (C99 §7.12.4.5, F.9.1.5): |x| reduced by __mica_rem_pio2f to r in [-π/4, π/4] and the quadrant
   q, then ±cos r or ∓sin r by the kernels, the pair rounded once. cos ±0 is 1; ±∞ is a NaN with EDOM
   (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float cosf(float x)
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
    if (ax < 0x1p-13f)
        return 1.0f;
    r.hi = ax;
    r.lo = 0.0f;
    if (ax > 0x1.921fb6p-1f)
        q = __mica_rem_pio2f(ax, &r);
    r = q & 1 ? __mica_sinf_k(r.hi, r.lo) : __mica_cosf_k(r.hi, r.lo);
    ax = r.hi + r.lo;
    return (q + 1) & 2 ? -ax : ax;
}
