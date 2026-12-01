/* sin (C99 §7.12.4.6, F.9.1.6): x reduced by __b8_rem_pio2 to r in [-π/4, π/4] and the quadrant q,
   then ±sin r or ±cos r by the kernels. ±0 is ±0, a tiny x itself; ±∞ is a NaN with EDOM
   (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO4 0x1.921fb54442d18p-1

double sin(double x)
{
    union __b8_dbits v;
    struct __b8_dd r, s;
    int q = 0;

    if (x != x)
        return x;
    if (x == HUGE_VAL || x == -HUGE_VAL) {
        errno = EDOM;
        v.u = __B8_DNAN;
        return v.d;
    }
    if (x < 0x1p-27 && x > -0x1p-27)
        return __b8_tiny(x);
    r.hi = x;
    r.lo = 0;
    if (x > PIO4 || x < -PIO4)
        q = __b8_rem_pio2(x, &r);
    s = q & 1 ? __b8_cos_k(r.hi, r.lo) : __b8_sin_k(r.hi, r.lo);
    return q & 2 ? -s.hi : s.hi;
}
