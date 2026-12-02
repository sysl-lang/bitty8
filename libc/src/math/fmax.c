/* fmax: the greater of x and y, a NaN standing for missing data, so the other is the answer (C99
   §7.12.12.2, F.9.9.2); of two zeros, +0. */
#include <math.h>
#include "__fp.h"

double fmax(double x, double y)
{
    union __mica_dbits v;

    if (x != x)
        return y;
    if (y != y)
        return x;
    v.d = x;
    return x > y || (x == y && !(v.b[7] & 0x80)) ? x : y;
}
