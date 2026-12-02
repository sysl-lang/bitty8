/* erfc (C99 §7.12.8.2, F.9.5.2): below 0.5 in magnitude, 1 ∓ erf with erf a pair from __mica_erf_small;
   beyond, from __mica_erfc_core: scaled once for x > 0 (0 with ERANGE past 27.3, an inexact tiny result
   ERANGE too), and 2 - erfc |x| for x < 0, which is 2 below -6. erfc -∞ is 2 and erfc +∞ +0
   (docs/libc.md § Transcendental functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double erfc(double x)
{
    struct __mica_dd q;
    double a, s, e;
    int n;

    if (x != x)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0.5) {
        q = __mica_erf_small(a);
        if (x < 0) {
            __MICA_TWO_SUM(s, e, 1.0, q.hi);
            return s + (e + q.lo);
        }
        __MICA_TWO_SUM(s, e, 1.0, -q.hi);
        return s + (e - q.lo);
    }
    if (x < 0) {
        if (a >= 6)
            return 2;
        q = __mica_erfc_core(a, &n);
        __MICA_TWO_SUM(s, e, 2.0, -__mica_scale2(q.hi, n));
        return s + (e - __mica_scale2(q.lo, n));
    }
    if (a >= 27.3) {
        if (a != HUGE_VAL)
            errno = ERANGE;
        return 0;
    }
    q = __mica_erfc_core(a, &n);
    return __mica_scaled(q.hi + q.lo, n, 1);
}
