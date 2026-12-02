/* log: the natural logarithm (C99 §7.12.6.7, F.9.3.7) by __mica_log_dd. log ±0 is -∞ with ERANGE (a
   pole), log 1 is +0, log +∞ is +∞, and a negative x is a NaN with EDOM (docs/libc.md
   § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double log(double x)
{
    union __mica_dbits v;

    if (x != x || x == HUGE_VAL)
        return x;
    if (x == 0) {
        errno = ERANGE;
        return -HUGE_VAL;
    }
    if (x < 0) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    return __mica_log_dd(x, 0).hi;
}
