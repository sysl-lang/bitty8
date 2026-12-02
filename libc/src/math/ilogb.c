/* ilogb: the unbiased exponent of x as an int, subnormals by their own (C99 §7.12.6.5); a zero gives
   FP_ILOGB0, an infinity INT_MAX and a NaN FP_ILOGBNAN, each with EDOM (F.9.3.5's invalid). */
#include <math.h>
#include <limits.h>
#include <errno.h>
#include "__fp.h"

int ilogb(double x)
{
    union __mica_dbits v;
    int e;

    v.d = x;
    if (!(v.u << 1) || __MICA_DFIELD(v.u) == 0x7FF) {
        errno = EDOM;
        return !(v.u << 1) ? FP_ILOGB0 : x != x ? FP_ILOGBNAN : INT_MAX;
    }
    __mica_unpack(v.u, &e);
    return e + 52;
}
