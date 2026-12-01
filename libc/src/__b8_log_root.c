/* __b8_log_root: log(a + sqrt(a^2 + one)) as a pair, one = 1 for asinh and -1 for acosh, a below
   2^28 (docs/libc.md § Transcendental functions). a^2 ± 1 is a pair from exact products, its root a
   pair (__b8_sqrt_dd plus the low part's share), a + root a pair, and its logarithm __b8_log_dd's;
   near a = 0 (asinh) and a = 1 (acosh) the argument of the logarithm is 1 + a small part kept whole. */
#include "__math.h"

struct __b8_dd __b8_log_root(double a, double one)
{
    struct __b8_dd p, v, r;
    double w, wl;

    p = __b8_mul_dd(a, a);
    __B8_TWO_SUM(v.hi, v.lo, p.hi, one);
    __B8_FAST_TWO_SUM(v.hi, v.lo, v.hi, v.lo + p.lo);
    r = __b8_sqrt_dd(v.hi);
    r.lo += v.lo * 0.5 / r.hi;
    __B8_TWO_SUM(w, wl, a, r.hi);
    __B8_FAST_TWO_SUM(w, wl, w, wl + r.lo);
    return __b8_log_dd(w, wl);
}
