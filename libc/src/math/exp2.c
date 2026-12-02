/* exp2: 2^x (C99 §7.12.6.2, F.9.3.2): exact for an integer x, by scaling 1; otherwise e^(x · log 2)
   with the product carried as a pair (log 2 split, x split by __mica_mul_dd), by __mica_expk. 2^±0 is 1,
   2^-∞ +0 and 2^+∞ +∞; overflow and underflow set ERANGE, an exact subnormal power not
   (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LN2_HI 0x1.62e42fefa39efp-1
#define LN2_LO 0x1.abc9e3b39803fp-56

double exp2(double x)
{
    struct __mica_dd p, y;
    double h, l;
    int n;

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
    if (x == (double)(long)x)
        return __mica_scaled(1, (int)x, 0);
    p = __mica_mul_dd(LN2_HI, x);
    __MICA_FAST_TWO_SUM(h, l, p.hi, p.lo + LN2_LO * x);
    y = __mica_expk(h, l, &n);
    return __mica_scaled(y.hi, n, 1);
}
