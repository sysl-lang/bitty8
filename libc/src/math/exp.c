/* exp: e^x (C99 §7.12.6.1, F.9.3.1) by __mica_expk, scaled once into the result's binade. e^±0 is 1,
   e^-∞ +0 and e^+∞ +∞; beyond log DBL_MAX the result overflows and below the subnormals' half it is
   +0, each with ERANGE (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double exp(double x)
{
    struct __mica_dd y;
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
    y = __mica_expk(x, 0, &n);
    return __mica_scaled(y.hi, n, 1);
}
