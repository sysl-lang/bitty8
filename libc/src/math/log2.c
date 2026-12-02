/* log2: the base-2 logarithm (C99 §7.12.6.10, F.9.3.10): m + log z / log 2 for x = z · 2^m, log z by
   __mica_logk and the product with 1/log 2 carried as a pair, so log2 of a power of two is exact. The
   special values and errors are log's (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define INVLN2_HI 0x1.71547652b82fep+0
#define INVLN2_LO 0x1.777d0ffda0d24p-56

double log2(double x)
{
    union __mica_dbits v;
    struct __mica_dd z, p;
    double s, e;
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
    z = __mica_logk(x, 0, &m);
    p = __mica_mul_dd(z.hi, INVLN2_HI);
    __MICA_TWO_SUM(s, e, (double)m, p.hi);
    return s + (e + (p.lo + (z.hi * INVLN2_LO + z.lo * INVLN2_HI)));
}
