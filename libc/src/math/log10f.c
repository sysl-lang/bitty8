/* log10f: the base-10 logarithm (C99 §7.12.6.8, F.9.3.8): the pair of __mica_logf_k times 1/log 10 as a
   pair, the leading product exact. Special values as logf's (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define K1 0x1.bcb7b2p-2f
#define K2 -0x1.5b235ep-27f

float log10f(float x)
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
