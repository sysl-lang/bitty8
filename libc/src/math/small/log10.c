/* log10, small tier (C99 §7.12.6.8, F.9.3.8): m log10 2 + log z / log 10 by __mica_small_logk. log z is
   y + yl exactly, y its top 21 bits h and the rest, and 1/log 10 a part of 21 bits and the rest, so h
   times the first is exact and the result is rounded once beside m log10 2, itself in two parts with
   the first of 42 bits. log10 1 is +0, log10 +∞ +∞; log10 ±0 is -∞ with ERANGE (a pole) and a negative
   x a NaN with EDOM (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define INVLN10 0x1.bcb7b1526e50ep-2
#define INVLN10_1 0x1.bcb7b00000000p-2
#define INVLN10_2 0x1.526e50e32a6abp-26
#define LOG10_2_1 0x1.34413509f7800p-2
#define LOG10_2_2 0x1.fef311f12b358p-46

double log10(double x)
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
    p = ((f - y) - p) * INVLN10 + ((y - h) * INVLN10_1 + y * INVLN10_2);
    return m * LOG10_2_1 + (h * INVLN10_1 + (p + m * LOG10_2_2));
}
