/* atanh (C99 §7.12.5.3, F.9.2.3): sign · log((1 + |x|)/(1 - |x|))/2, numerator and denominator exact
   pairs, the quotient a pair (__mica_div_dd) and its logarithm __mica_log_dd's. ±0 and a tiny x are
   themselves; ±1 is ±∞ with ERANGE (a pole); |x| > 1 is a NaN with EDOM (docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double atanh(double x)
{
    union __mica_dbits v;
    struct __mica_dd n, d, l;
    double a, r;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a > 1) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (a == 1) {
        errno = ERANGE;
        return x < 0 ? -HUGE_VAL : HUGE_VAL;
    }
    if (a < 0x1p-28)
        return __mica_tiny(x);
    __MICA_TWO_SUM(n.hi, n.lo, 1.0, a);
    __MICA_TWO_SUM(d.hi, d.lo, 1.0, -a);
    n = __mica_div_dd(n, d);
    l = __mica_log_dd(n.hi, n.lo);
    r = 0.5 * (l.hi + l.lo);
    return x < 0 ? -r : r;
}
