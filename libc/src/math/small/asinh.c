/* asinh, small tier (C99 §7.12.5.2, F.9.2.2): with a = |x|, below 2 log1p(a + a^2/(1 + sqrt(1 + a^2))),
   which keeps the small part whole; to 2^28 log(2a + 1/(a + sqrt(a^2 + 1))); beyond, log a + log 2.
   ±0, ±∞ and a tiny x are themselves (docs/libc.md § The small math tier). */
#include <math.h>
#include "__math.h"

#define LN2 0x1.62e42fefa39efp-1

double asinh(double x)
{
    double a, r;

    if (x != x || x == HUGE_VAL || x == -HUGE_VAL)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-28)
        return __mica_tiny(x);
    if (a > 0x1p28)
        r = log(a) + LN2;
    else if (a > 2)
        r = log(2 * a + 1 / (a + __mica_small_sqrt(a * a + 1)));
    else
        r = log1p(a + a * a / (1 + __mica_small_sqrt(1 + a * a)));
    return x < 0 ? -r : r;
}
