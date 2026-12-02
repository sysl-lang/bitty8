/* __mica_signbit: signbit of a double or a long double, 1 when its sign bit is set, NaNs and zeros
   included (C99 §7.12.3.6). */
#include <math.h>
#include "__fp.h"

int __mica_signbit(double x)
{
    union __mica_dbits v;

    v.d = x;
    return v.b[7] >> 7;
}
