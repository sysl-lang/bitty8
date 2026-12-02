/* __mica_gamma_small: Γ(x) as a pair, its sign included, for -8 < x < 8 not an integer at or below 0
   (docs/libc.md § Transcendental functions). With t = x - round(x) and n = round(x) - 1, Γ(x) is
   Γ(1 + t) times (t + 1)…(t + n) for n > 0 and divided by t (t - 1)…(t + n + 1) for n < 0: each
   factor is exact, x's own bits shifted by an integer no larger than x, and the product a pair, so
   Γ(x) = product / __mica_rgam(t) or 1 / (__mica_rgam(t) · product), the quotient a pair. */
#include <math.h>
#include "__math.h"

/* a · b for pairs. */
static struct __mica_dd mul2(struct __mica_dd a, struct __mica_dd b)
{
    struct __mica_dd p = __mica_mul_dd(a.hi, b.hi), r;

    __MICA_FAST_TWO_SUM(r.hi, r.lo, p.hi, p.lo + (a.hi * b.lo + a.lo * b.hi));
    return r;
}

struct __mica_dd __mica_gamma_small(double x)
{
    struct __mica_dd r, p, f, one;
    double rx = floor(x + 0.5), t = x - rx;
    int n = (int)rx - 1, i;

    r = __mica_rgam(t);
    p.hi = 1;
    p.lo = 0;
    f.lo = 0;
    if (n > 0) {
        for (i = 1; i <= n; i++) {
            f.hi = t + i;
            p = mul2(p, f);
        }
        return __mica_div_dd(p, r);
    }
    for (i = n + 1; i <= 0; i++) {
        f.hi = t + i;
        p = mul2(p, f);
    }
    one.hi = 1;
    one.lo = 0;
    return __mica_div_dd(one, mul2(r, p));
}
