/* log1p: log(1 + x) (C99 §7.12.6.9, F.9.3.9), accurate near 0: 1 + x is formed exactly as a pair and
   its logarithm taken by __mica_log_dd, whose table entry for z near 1 is c = 1, so u = z - 1 carries
   every bit of x. ±0 is ±0, -1 is -∞ with ERANGE (a pole), below -1 a NaN with EDOM, +∞ +∞
   (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double log1p(double x)
{
    union __mica_dbits v;
    double s, e;

    if (x != x || x == HUGE_VAL)
        return x;
    if (x == -1) {
        errno = ERANGE;
        return -HUGE_VAL;
    }
    if (x < -1) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (x < 0x1p-54 && x > -0x1p-54)
        return __mica_tiny(x);
    __MICA_TWO_SUM(s, e, 1.0, x);
    return __mica_log_dd(s, e).hi;
}
