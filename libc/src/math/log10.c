/* log10: the base-10 logarithm (C99 §7.12.6.8, F.9.3.8): m · log10 2 + log z / log 10 for x = z · 2^m,
   log z by __mica_logk and both products carried as pairs. The special values and errors are log's
   (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define INVLN10_HI 0x1.bcb7b1526e50ep-2
#define INVLN10_LO 0x1.95355baaafad3p-57
#define LOG10_2_HI 0x1.34413509f79ffp-2
#define LOG10_2_LO -0x1.9dc1da994fd21p-59

double log10(double x)
{
    union __mica_dbits v;
    struct __mica_dd z, p, q;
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
    p = __mica_mul_dd(z.hi, INVLN10_HI);
    q = __mica_mul_dd((double)m, LOG10_2_HI);
    __MICA_TWO_SUM(s, e, q.hi, p.hi);
    return s + ((e + (p.lo + (z.hi * INVLN10_LO + z.lo * INVLN10_HI))) + (q.lo + m * LOG10_2_LO));
}
