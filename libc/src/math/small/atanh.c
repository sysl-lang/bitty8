/* atanh, small tier (C99 §7.12.5.3, F.9.2.3): with a = |x|, log1p(2a/(1 - a))/2, below 1/2 written
   log1p(2a + 2a^2/(1 - a))/2 so the small part is rounded apart from 2a. ±0 and a tiny x are
   themselves; ±1 is ±∞ with ERANGE (a pole) and |x| > 1 a NaN with EDOM (docs/libc.md § The small math
   tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double atanh(double x)
{
    union __mica_dbits v;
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
    if (a < 0.5)
        r = 0.5 * log1p(2 * a + 2 * a * a / (1 - a));
    else
        r = 0.5 * log1p(2 * a / (1 - a));
    return x < 0 ? -r : r;
}
