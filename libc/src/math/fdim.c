/* fdim: x - y when x > y, else +0; a NaN when either is one (C99 §7.12.12.1, F.9.9.1). ERANGE when the
   difference of finite values overflows. */
#include <math.h>
#include <errno.h>
#include "__fp.h"

double fdim(double x, double y)
{
    union __mica_dbits v;

    if (x != x || y != y)
        return x + y;
    if (!(x > y))
        return 0.0;
    v.d = x - y;
    if (__MICA_DFIELD(v.u) == 0x7FF && x - x == 0 && y - y == 0)
        errno = ERANGE;
    return v.d;
}
