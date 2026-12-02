/* erfc, small tier (C99 §7.12.8.2, F.9.5.2): below 0.75 in magnitude, 1 - erf x by erf (1 - x itself
   below 2^-56, where erf's own tiny result would be ERANGE); beyond, from
   __mica_small_erfc_k: scaled once for x > 0 (0 with ERANGE past 27.3, an inexact tiny result ERANGE
   too), and 2 - erfc |x| for x < 0, which is 2 below -6. erfc -∞ is 2 and erfc +∞ +0 (docs/libc.md
   § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double erfc(double x)
{
    double a, y;
    int n;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-56)
        return 1 - x;
    if (a < 0.75)
        return 1 - erf(x);
    if (x < 0) {
        if (a >= 6)
            return 2;
        y = __mica_small_erfc_k(a, &n);
        return 2 - __mica_scale2(y, n);
    }
    if (a >= 27.3) {
        if (a != HUGE_VAL)
            errno = ERANGE;
        return 0;
    }
    y = __mica_small_erfc_k(a, &n);
    return __mica_small_scaled(y, n, 1);
}
