/* exp, small tier: e^x (C99 §7.12.6.1, F.9.3.1) by __mica_small_expk, scaled once into the result's
   binade. The special values and errors are the exact tier's: e^±0 is 1, e^-∞ +0 and e^+∞ +∞; beyond
   log DBL_MAX the result overflows and below the subnormals' half it is +0, each with ERANGE
   (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double exp(double x)
{
    double e;
    int n;

    if (x != x)
        return x;
    if (x > 709.782712893384) {
        if (x != HUGE_VAL)
            errno = ERANGE;
        return HUGE_VAL;
    }
    if (x < -745.1332191019412) {
        if (x != -HUGE_VAL)
            errno = ERANGE;
        return 0;
    }
    if (x < 0x1p-54 && x > -0x1p-54)
        return 1 + x;
    e = __mica_small_expk(x, 0, &n);
    return __mica_small_scaled(1 + e, n, 1);
}
