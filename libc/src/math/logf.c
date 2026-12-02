/* logf: the natural logarithm (C99 §7.12.6.7, F.9.3.7), the pair of __mica_logf_k rounded once. log ±0
   is -∞ with ERANGE (a pole), log 1 is +0, log +∞ is +∞, and a negative x is a NaN with EDOM
   (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float logf(float x)
{
    struct __mica_ff r;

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
    return r.hi + r.lo;
}
