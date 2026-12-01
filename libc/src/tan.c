/* tan (C99 §7.12.4.7, F.9.1.7): x reduced by __b8_rem_pio2, then sin r / cos r, or -cos r / sin r in
   an odd quadrant, each kernel's result a pair and the quotient one too (__b8_div_dd), rounded once.
   ±0 is ±0, a tiny x itself; ±∞ is a NaN with EDOM (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO4 0x1.921fb54442d18p-1

double tan(double x)
{
    union __b8_dbits v;
    struct __b8_dd r, s, c;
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
    s = __b8_sin_k(r.hi, r.lo);
    c = __b8_cos_k(r.hi, r.lo);
    if (q & 1)
        return -__b8_div_dd(c, s).hi;
    return __b8_div_dd(s, c).hi;
}
