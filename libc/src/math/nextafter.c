/* nextafter: the next double after x toward y; y when they are equal, a NaN when either is one (C99
   §7.12.11.3, F.9.8.3). ERANGE when a finite x steps to an infinity, or the result is subnormal or
   zero; nexttoward is the same function, long double being double's format. */
#include <math.h>
#include <errno.h>
#include "__fp.h"

double nextafter(double x, double y)
{
    union __mica_dbits v;

    if (x != x || y != y)
        return x + y;
    if (x == y)
        return y;
    v.d = x;
    if (x == 0)
        v.u = 1;
    else if ((x < y) == (x > 0))
        v.u++;
    else
        v.u--;
    if (x == 0)
        v.d = y > 0 ? v.d : -v.d;
    if (__MICA_DFIELD(v.u) == 0x7FF || !__MICA_DFIELD(v.u))
        errno = ERANGE;
    return v.d;
}
