/* cosh, small tier (C99 §7.12.5.4, F.9.2.4): to 22, (e + 1/e)/2 with e = e^|x| from __mica_small_expk;
   beyond, e^|x|/2 scaled once, which overflows (ERANGE) past 710.4758600739440. ±0 and a tiny x are 1,
   ±∞ +∞ (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double cosh(double x)
{
    double a, e;
    int n;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a == HUGE_VAL)
        return a;
    if (a < 0x1p-27)
        return 1;
    if (a > 710.4758600739440) {
        errno = ERANGE;
        return HUGE_VAL;
    }
    e = 1 + __mica_small_expk(a, 0, &n);
    if (a >= 22)
        return __mica_small_scaled(e, n - 1, 1);
    e = __mica_scale2(e, n);
    return 0.5 * (e + 1 / e);
}
