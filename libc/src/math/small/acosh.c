/* acosh, small tier (C99 §7.12.5.1, F.9.2.1): to 2, with t = x - 1 exact, log1p(t + sqrt(2t + t^2)); to
   2^28 log(2x - 1/(x + sqrt(x^2 - 1))); beyond, log x + log 2. acosh 1 is +0, +∞ +∞; below 1 a NaN
   with EDOM (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LN2 0x1.62e42fefa39efp-1

double acosh(double x)
{
    union __mica_dbits v;
    double t;

    if (x != x || x == HUGE_VAL)
        return x;
    if (x < 1) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (x == 1)
        return 0;
    if (x > 0x1p28)
        return log(x) + LN2;
    if (x > 2)
        return log(2 * x - 1 / (x + __mica_small_sqrt(x * x - 1)));
    t = x - 1;
    return log1p(t + __mica_small_sqrt(2 * t + t * t));
}
