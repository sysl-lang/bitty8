/* atan, small tier (C99 §7.12.4.3, F.9.1.3): __mica_small_atan of |x|, the sign restored. ±0 is ±0, a tiny
   x itself, ±∞ ±π/2 (docs/libc.md § The small math tier). */
#include <math.h>
#include "__math.h"

#define PIO2_HI 0x1.921fb54442d18p+0

double atan(double x)
{
    double a, r;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-27)
        return __mica_tiny(x);
    r = a > 0x1p66 ? PIO2_HI : __mica_small_atan(a, 1);
    return x < 0 ? -r : r;
}
