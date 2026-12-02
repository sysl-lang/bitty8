/* log1p, small tier (C99 §7.12.6.9, F.9.3.9): u = 1 + x rounded, e = 1 + x - u exactly, and
   log(1 + x) = log u + e/u, log u by __mica_small_logk as log's. ±0 is ±0, a tiny x itself, +∞ +∞;
   log1p(-1) is -∞ with ERANGE (a pole) and below -1 a NaN with EDOM (docs/libc.md § The small math
   tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LN2_1 0x1.62e42fefa3800p-1
#define LN2_2 0x1.ef35793c76730p-45

double log1p(double x)
{
    union __mica_dbits v;
    double u, e, p, f;
    int m;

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
    __MICA_TWO_SUM(u, e, 1.0, x);
    p = __mica_small_logk(u, &m, &f);
    return m * LN2_1 + (f - (p - (m * LN2_2 + e / u)));
}
