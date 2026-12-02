/* asinh (C99 §7.12.5.2, F.9.2.2): sign · log(|x| + sqrt(x^2 + 1)) by __mica_log_root; past 2^28,
   log |x| + log 2 as pairs. ±0, ±∞ and a tiny x are themselves (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

#define LN2_HI 0x1.62e42fefa39efp-1
#define LN2_LO 0x1.abc9e3b39803fp-56

double asinh(double x)
{
    struct __mica_dd l;
    double a, s, e, r;

    if (x != x || x == HUGE_VAL || x == -HUGE_VAL)
        return x;
    a = x < 0 ? -x : x;
    if (a < 0x1p-28)
        return __mica_tiny(x);
    if (a > 0x1p28) {
        l = __mica_log_dd(a, 0);
        __MICA_TWO_SUM(s, e, l.hi, LN2_HI);
        r = s + (e + (l.lo + LN2_LO));
    } else {
        r = __mica_log_root(a, 1).hi;
    }
    return x < 0 ? -r : r;
}
