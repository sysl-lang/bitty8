/* log2f: the base-2 logarithm (C99 §7.12.6.10, F.9.3.10): the pair of __mica_logf_k times 1/log 2 as a
   pair, the leading product exact, so log2 of a power of two is exact. Special values as logf's
   (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define K1 0x1.715476p+0f
#define K2 0x1.4ae0cp-26f

float log2f(float x)
{
    struct __mica_ff r, p;

    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x == 0.0f) {
        errno = ERANGE;
        return -HUGE_VALF;
    }
    if (x < 0.0f) {
        errno = EDOM;
        return NAN;
    }
    r = __mica_logf_k(x, 0.0f);
    p = __mica_mul_ff(r.hi, K1);
    return p.hi + (p.lo + (r.hi * K2 + r.lo * K1));
}
