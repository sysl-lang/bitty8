/* asinhf (C99 §7.12.5.2, F.9.2.2): sign · log(|x| + sqrt(x^2 + 1)) by __mica_log_rootf. ±0, ±∞ and a
   tiny x are themselves, a subnormal one with ERANGE (docs/libc.md § The float forms). */
#include <math.h>
#include "__math.h"

float asinhf(float x)
{
    float a = x < 0.0f ? -x : x;

    if (x != x || a == HUGE_VALF)
        return x + x;
    if (a < 0x1p-12f)
        return __mica_tinyf(x);
    a = __mica_log_rootf(a, 1.0f);
    return x < 0.0f ? -a : a;
}
