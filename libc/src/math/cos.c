/* cos (C99 §7.12.4.5, F.9.1.5): x reduced by __mica_rem_pio2 to r in [-π/4, π/4] and the quadrant q,
   then ±cos r or ±sin r by the kernels. ±0 is 1; ±∞ is a NaN with EDOM (docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO4 0x1.921fb54442d18p-1

double cos(double x)
{
    union __mica_dbits v;
    struct __mica_dd r, s;
    int q = 0;

    if (x != x)
        return x;
    if (x == HUGE_VAL || x == -HUGE_VAL) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (x < 0x1p-27 && x > -0x1p-27)
        return 1;
    r.hi = x;
    r.lo = 0;
    if (x > PIO4 || x < -PIO4)
        q = __mica_rem_pio2(x, &r);
    q = (q + 1) & 3;
    s = q & 1 ? __mica_cos_k(r.hi, r.lo) : __mica_sin_k(r.hi, r.lo);
    return q & 2 ? -s.hi : s.hi;
}
