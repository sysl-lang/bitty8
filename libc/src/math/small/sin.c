/* sin, small tier (C99 §7.12.4.6, F.9.1.6): x reduced by __mica_small_rem_pio2 to r in [-π/4, π/4] and
   the quadrant q, then ±sin r or ±cos r by the kernels. ±0 is ±0, a tiny x itself; ±∞ is a NaN with
   EDOM, and so is every |x| from 2^20 · π/2 on, whose reduction needs more of π than the tier carries
   (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO4 0x1.921fb54442d18p-1
#define BOUND 0x1.921fb54442d18p+20

double sin(double x)
{
    union __mica_dbits v;
    double r[2], s;
    int q = 0;

    if (x != x)
        return x;
    if (x >= BOUND || x <= -BOUND) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (x < 0x1p-27 && x > -0x1p-27)
        return __mica_tiny(x);
    r[0] = x;
    r[1] = 0;
    if (x > PIO4 || x < -PIO4)
        q = __mica_small_rem_pio2(x, r);
    s = q & 1 ? __mica_small_cos_k(r[0], r[1]) : __mica_small_sin_k(r[0], r[1]);
    return q & 2 ? -s : s;
}
