/* hypot: sqrt(x^2 + y^2) without undue overflow or underflow (C99 §7.12.7.3, F.9.4.3). With a the
   larger magnitude and b the smaller, both are scaled by the power of two that brings a into [1, 2);
   a^2 + b^2 is then formed as a pair from exact products, its square root r corrected once by the
   remainder, and the sum scaled back and rounded once — exact when the remainder is 0. When b is
   below a by more than 2^60 the answer is a + b. hypot(±∞, y) is +∞ even for a NaN y, hypot(x, ±0)
   is |x|; overflow sets ERANGE (docs/libc.md § Transcendental functions). */
#include <math.h>
#include "__math.h"

double hypot(double x, double y)
{
    union __mica_dbits v;
    struct __mica_dd pa, pb, p;
    double a, b, s, e, sh, sl, r, res;
    int k = 0, fa, fb;

    if (x == HUGE_VAL || x == -HUGE_VAL || y == HUGE_VAL || y == -HUGE_VAL)
        return HUGE_VAL;
    if (x != x || y != y)
        return x + y;
    a = x < 0 ? -x : x;
    b = y < 0 ? -y : y;
    if (a < b) {
        s = a;
        a = b;
        b = s;
    }
    if (b == 0)
        return a;
    v.d = a;
    fa = ((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4);
    v.d = b;
    fb = ((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4);
    if (fa - fb > 60)
        return a + b;
    if (a < 0x1p-900) {
        a *= 0x1p600;
        b *= 0x1p600;
        k = -600;
        v.d = a;
        fa = ((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4);
    }
    k += fa - 1023;
    a = __mica_scale2(a, 1023 - fa);
    b = __mica_scale2(b, 1023 - fa);
    pa = __mica_mul_dd(a, a);
    pb = __mica_mul_dd(b, b);
    __MICA_TWO_SUM(s, e, pa.hi, pb.hi);
    __MICA_FAST_TWO_SUM(sh, sl, s, (e + pa.lo) + pb.lo);
    r = sqrt(sh);
    p = __mica_mul_dd(r, r);
    res = ((sh - p.hi) - p.lo) + sl;
    return __mica_scaled(r + res * 0.5 / r, k, res != 0);
}
