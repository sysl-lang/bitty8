/* lgamma, small tier: log |Γ(x)| (C99 §7.12.8.3, F.9.5.3). Between -8 and 3, x = k + t with k the
   nearest integer: 1/Γ(1 + t) = 1 + t w and 1/Γ(2 + t) = 1 + t v by __mica_small_rgam, so near 1 lgamma is
   -log1p(t w) and near 2 -log1p(t v), each keeping its relative precision at the zero; from 2.5 the
   logarithm of t + 2 is added, and below 0.5 that of t - 0 ... t + k taken away. From 3,
   Stirling's series as a pair (__mica_small_lgamma_big), past 2^1000 scaled down and back once,
   overflowing with ERANGE; at or below -8, log π - log |x sin π x| - log Γ(-x). Near the zeros below -2
   the error is small absolutely, not relatively. Below 2^-54 in magnitude it is -log |x|. lgamma 1 and
   2 are +0, ±∞ +∞, and a non-positive integer +∞ with ERANGE (a pole) (docs/libc.md § The small math
   tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LNPI 0x1.250d048e7a1bdp+0

double lgamma(double x)
{
    struct __mica_dd p;
    double a, t, w, q;
    int k, i;

    if (x != x)
        return x;
    if (x == HUGE_VAL || x == -HUGE_VAL)
        return HUGE_VAL;
    if (x <= 0 && (x <= -0x1p52 || x == (x - 0x1p52) + 0x1p52)) {
        errno = ERANGE;
        return HUGE_VAL;
    }
    a = x < 0 ? -x : x;
    if (a < 0x1p-54)
        return -log(a);
    if (x >= 3) {
        if (x > 0x1p1000) {
            p = __mica_small_lgamma_big(x, 0x1p-64);
            return __mica_small_scaled(p.hi + p.lo, 64, 1);
        }
        p = __mica_small_lgamma_big(x, 1);
        return p.hi + p.lo;
    }
    if (x <= -8) {
        p = __mica_small_lgamma_big(a, 1);
        return (LNPI - log(a * __mica_small_sinpi(x))) - p.hi - p.lo;
    }
    k = (int)(x < 0 ? x - 0.5 : x + 0.5);
    t = x - k;
    w = __mica_small_rgam(t, k > 1);
    if (k <= 1) {
        q = 1;
        for (i = 0; i < 1 - k; i++)
            q *= t - i;
        if (q < 0)
            q = -q;
        if (k == 1)
            return 0 - log1p(t * w);
        return 0 - log1p(t * w) - log(q);
    }
    w = 0 - log1p(t * w);
    if (k == 2)
        return w;
    q = 1;
    for (i = 2; i < k; i++)
        q *= t + i;
    return log(q) + w;
}
