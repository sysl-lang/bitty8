/* tanf (C99 §7.12.4.7, F.9.1.7): |x| reduced by __mica_rem_pio2f to r in [-π/4, π/4] and the quadrant
   q. Within π/8, tan r = sin r / cos r, the kernels' pairs divided as pairs; beyond, r = ±π/4 + s
   with s summed exactly and |s| <= π/8, and tan r = (±1 + t)/(1 ∓ t) with t = tan s, so the sine
   kernel's correction stays a few hundredths of its value. For an odd q the quotient is turned over
   and negated. The quotient is rounded once. ±0 is ±0, a tiny x itself (a subnormal one with ERANGE);
   ±∞ is a NaN with EDOM (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO4_HI 0x1.921fb6p-1f
#define PIO4_LO -0x1.777a5cp-26f

float tanf(float x)
{
    struct __mica_ff r, n, d;
    float ax = x < 0.0f ? -x : x, sg = 0.0f, e;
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
    if (ax > PIO4_HI)
        q = __mica_rem_pio2f(ax, &r);
    if (r.hi > 0x1.921fb6p-2f || r.hi < -0x1.921fb6p-2f) {
        sg = r.hi > 0.0f ? 1.0f : -1.0f;
        __MICA_FTWO_SUM(r.hi, e, r.hi, -sg * PIO4_HI);
        r.lo += e - sg * PIO4_LO;
    }
    n = __mica_sinf_k(r.hi, r.lo);
    d = __mica_cosf_k(r.hi, r.lo);
    if (sg != 0.0f) {
        r = __mica_div_ff(n.hi, n.lo, d.hi, d.lo);
        __MICA_FTWO_SUM(n.hi, n.lo, sg, r.hi);
        n.lo += r.lo;
        __MICA_FTWO_SUM(d.hi, d.lo, 1.0f, -sg * r.hi);
        d.lo -= sg * r.lo;
    }
    r = q & 1 ? __mica_div_ff(-d.hi, -d.lo, n.hi, n.lo) : __mica_div_ff(n.hi, n.lo, d.hi, d.lo);
    ax = r.hi + r.lo;
    return x < 0.0f ? -ax : ax;
}
