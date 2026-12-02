/* scalbln: x · 2^n, rounded once into the subnormals by __mica_pack, ±HUGE_VAL and ERANGE past the
   largest double, ERANGE for an inexact tiny result (C99 §7.12.6.13, F.9.3.13). A zero, an infinity
   or a NaN is x itself. */
#include <math.h>
#include "__fp.h"

double scalbln(double x, long n)
{
    union __mica_dbits v;
    unsigned long long m;
    int e;

    v.d = x;
    if (!(v.u << 1) || __MICA_DFIELD(v.u) == 0x7FF)
        return x;
    m = __mica_unpack(v.u, &e);
    /* Past ±3000 every result is an infinity or a zero, as it is at ±3000. */
    if (n > 3000)
        n = 3000;
    if (n < -3000)
        n = -3000;
    v.u = __mica_pack(m, e + (int)n, v.b[7] >> 7, 0);
    return v.d;
}
