/* exp2f: 2^x (C99 §7.12.6.2, F.9.3.2) as e^(x · log 2) by __mica_expf_k, the product a pair: x split
   into its top 12 bits and the rest, log 2 into 12 bits and a float. An integer x gives 2^x exactly,
   a subnormal one without ERANGE. 2^±0 is 1, 2^-∞ +0 and 2^+∞ +∞; overflow and underflow set ERANGE
   (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define L1 0x1.62ep-1f
#define L2 0x1.0bfbe8p-15f

float exp2f(float x)
{
    struct __mica_ff y;
    float x1;
    int n;

    if (x != x || x == HUGE_VALF)
        return x + x;
    if (x >= 128.0f) {
        errno = ERANGE;
        return HUGE_VALF;
    }
    if (x < -150.0f) {
        if (x != -HUGE_VALF)
            errno = ERANGE;
        return 0.0f;
    }
    if (x < 0x1p-25f && x > -0x1p-25f)
        return 1.0f + x;
    __MICA_HI12(x1, x);
    y = __mica_expf_k(x1 * L1, (x - x1) * L1 + x * L2, &n);
    return __mica_scaledf(y.hi, y.lo, n, !__mica_kindf(x));
}
