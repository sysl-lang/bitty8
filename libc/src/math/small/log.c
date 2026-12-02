/* log, small tier (C99 §7.12.6.7, F.9.3.7): m log 2 + log z by __mica_small_logk, log 2 in two parts
   with the first of 42 bits, so m times it is exact. log 1 is +0, log +∞ +∞; log ±0 is -∞ with ERANGE
   (a pole) and a negative x a NaN with EDOM (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LN2_1 0x1.62e42fefa3800p-1
#define LN2_2 0x1.ef35793c76730p-45

double log(double x)
{
    union __mica_dbits v;
    double p, f;
    int m;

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
    p = __mica_small_logk(x, &m, &f);
    return m * LN2_1 + (f - (p - m * LN2_2));
}
