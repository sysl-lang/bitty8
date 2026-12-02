/* log1pf: log(1 + x) (C99 §7.12.6.9, F.9.3.9), accurate near 0: 1 + x is formed exactly as a pair and
   its logarithm taken by __mica_logf_k, whose table entry for z near 1 is c = 1, so u carries every
   bit of x. ±0 is ±0, a subnormal x itself with ERANGE, -1 is -∞ with ERANGE (a pole), below -1 a
   NaN with EDOM, +∞ +∞ (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float log1pf(float x)
{
    struct __mica_ff r;
    float s, e;

    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x == -1.0f) {
        errno = ERANGE;
        return -HUGE_VALF;
    }
    if (x < -1.0f) {
        errno = EDOM;
        return NAN;
    }
    if (x < 0x1p-26f && x > -0x1p-26f)
        return __mica_tinyf(x);
    __MICA_FTWO_SUM(s, e, 1.0f, x);
    r = __mica_logf_k(s, e);
    return r.hi + r.lo;
}
