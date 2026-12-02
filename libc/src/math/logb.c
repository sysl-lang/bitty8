/* logb: the unbiased exponent of x as a double, subnormals by their own (C99 §7.12.6.11, F.9.3.11);
   a zero gives -HUGE_VAL with ERANGE, an infinity +HUGE_VAL, and a NaN a NaN. */
#include <math.h>
#include <errno.h>
#include "__fp.h"

double logb(double x)
{
    union __mica_dbits v;
    int e;

    v.d = x;
    if (x != x)
        return x;
    if (!(v.u << 1)) {
        errno = ERANGE;
        return -HUGE_VAL;
    }
    if (__MICA_DFIELD(v.u) == 0x7FF)
        return HUGE_VAL;
    __mica_unpack(v.u, &e);
    return e + 52;
}
