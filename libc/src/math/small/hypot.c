/* hypot, small tier: sqrt(x^2 + y^2) without undue overflow or underflow (C99 §7.12.7.3, F.9.4.3). With
   a the larger magnitude and b the smaller, both are scaled by the power of two that brings a into
   [1, 2), a^2 + b^2 is summed in doubles and its square root scaled back and rounded once. When b is
   below a by more than 2^60 the answer is a + b. hypot(±∞, y) is +∞ even for a NaN y, hypot(x, ±0) is
   |x|; overflow sets ERANGE (docs/libc.md § The small math tier). */
#include <math.h>
#include "__math.h"

double hypot(double x, double y)
{
    union __mica_dbits v;
    double a, b, s, r;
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
    s = a * a + b * b;
    r = __mica_small_sqrt(s);
    return __mica_small_scaled(r, k, r * r != s);
}
