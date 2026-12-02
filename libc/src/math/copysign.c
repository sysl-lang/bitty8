/* copysign: |x| with y's sign bit, NaNs included (C99 §7.12.11.1, F.9.8.1). */
#include <math.h>
#include "__fp.h"

double copysign(double x, double y)
{
    union __mica_dbits v, s;

    v.d = x;
    s.d = y;
    v.b[7] = (unsigned char)((v.b[7] & 0x7F) | (s.b[7] & 0x80));
    return v.d;
}
