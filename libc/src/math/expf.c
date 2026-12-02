/* expf: e^x (C99 §7.12.6.1, F.9.3.1) by __mica_expf_k, the pair summed and scaled by 2^n, rounding
   once into the subnormals. e^±0 is 1, e^-∞ +0 and e^+∞ +∞ without an error; past log FLT_MAX the
   result overflows and below the subnormals' half it is +0, each with ERANGE (docs/libc.md § The float
   forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float expf(float x)
{
    struct __mica_ff y;
    int n;

    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x > 89.0f) {
        errno = ERANGE;
        return HUGE_VALF;
    }
    if (x < -104.0f) {
        if (x != -HUGE_VALF)
            errno = ERANGE;
        return 0.0f;
    }
    if (x < 0x1p-25f && x > -0x1p-25f)
        return 1.0f + x;
    y = __mica_expf_k(x, 0.0f, &n);
    return __mica_scaledf(y.hi, y.lo, n, 1);
}
