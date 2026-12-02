/* __mica_gammaf_small: Γ(x) as a signed pair for -8 < x < 8, x not an integer <= 0. With n the integer
   nearest x and t = x - n, |t| <= 1/2 (exact), Γ(x) = (t + 1)(t + 2)...(t + n - 1) / (1/Γ(1 + t)) for
   n >= 1, and 1 / ((1/Γ(1 + t)) x (x + 1)...(t)) for n <= 0: every factor x + j is exact, the products
   are pairs, 1/Γ(1 + t) comes from __mica_rgamf and the quotient from __mica_div_ff (docs/libc.md § The
   float forms). */
#include "__math.h"

struct __mica_ff __mica_gammaf_small(float x)
{
    struct __mica_ff a, num, den, p;
    float t, k;
    int n, j;

    k = __mica_integralf(x, 3);
    n = (int)k;
    t = x - k;
    a = __mica_rgamf(t);
    __MICA_FTWO_SUM(den.hi, den.lo, 1.0f, a.hi);
    den.lo += a.lo;
    num.hi = 1.0f;
    num.lo = 0.0f;
    for (k = t, j = 1; j < n; j++) {
        k += 1.0f;
        p = __mica_mul_ff(num.hi, k);
        p.lo += num.lo * k;
        __MICA_FFAST_TWO_SUM(num.hi, num.lo, p.hi, p.lo);
    }
    for (k = x, j = 0; j <= -n; j++, k += 1.0f) {
        p = __mica_mul_ff(den.hi, k);
        p.lo += den.lo * k;
        __MICA_FFAST_TWO_SUM(den.hi, den.lo, p.hi, p.lo);
    }
    return __mica_div_ff(num.hi, num.lo, den.hi, den.lo);
}
