/* fabs: |x|, the sign bit cleared, a NaN's too (C99 §7.12.7.2, F.9.4.2). */
#include <math.h>
#include "__fp.h"

double fabs(double x)
{
    union __mica_dbits v;

    v.d = x;
    v.b[7] &= 0x7F;
    return v.d;
}
