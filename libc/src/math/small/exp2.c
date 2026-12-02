/* exp2, small tier: 2^x (C99 §7.12.6.2, F.9.3.2): exact for an integer x, by scaling 1; otherwise
   x = k + f with k the nearest integer, f exact, and 2^f = e^(f · log 2) by __mica_small_expk. 2^±0 is
   1, 2^-∞ +0 and 2^+∞ +∞; overflow and underflow set ERANGE, an exact subnormal power not
   (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LN2 0x1.62e42fefa39efp-1

double exp2(double x)
{
    double e;
    int k, n;

    if (x != x)
        return x;
    if (x >= 1024) {
        if (x != HUGE_VAL)
            errno = ERANGE;
        return HUGE_VAL;
    }
    if (x < -1075) {
        if (x != -HUGE_VAL)
            errno = ERANGE;
        return 0;
    }
    k = (int)(x < 0 ? x - 0.5 : x + 0.5);
    if (x == k)
        return __mica_small_scaled(1, k, 0);
    e = __mica_small_expk((x - k) * LN2, 0, &n);
    return __mica_small_scaled(1 + e, n + k, 1);
}
