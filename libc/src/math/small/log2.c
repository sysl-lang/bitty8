/* log2, small tier (C99 §7.12.6.10, F.9.3.10): m + log z / log 2 by __mica_small_logk, so log2 of a
   power of two is exact. log z is y + yl exactly, y its top 21 bits h and the rest, and 1/log 2 a part
   of 21 bits and the rest, so h times the first is exact and the result is rounded once beside m.
   log2 1 is +0, log2 +∞ +∞; log2 ±0 is -∞ with ERANGE (a pole) and a negative x a NaN with EDOM
   (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define INVLN2 0x1.71547652b82fep+0
#define INVLN2_1 0x1.7154700000000p+0
#define INVLN2_2 0x1.94ae0bf85ddf4p-22

double log2(double x)
{
    union __mica_dbits v;
    double p, f, y, h;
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
    y = f - p;
    __MICA_HI21(h, y);
    p = ((f - y) - p) * INVLN2 + ((y - h) * INVLN2_1 + y * INVLN2_2);
    return m + (h * INVLN2_1 + p);
}
