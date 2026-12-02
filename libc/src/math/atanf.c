/* atanf (C99 §7.12.4.3, F.9.1.3): atan |x| by __mica_atanf_k(|x|, 1), the pair rounded once; past 2^26
   the answer is π/2 rounded. ±0 is ±0, a tiny x itself (a subnormal one with ERANGE), ±∞ ±π/2
   (docs/libc.md § The float forms). */
#include <math.h>
#include "__math.h"

float atanf(float x)
{
    struct __mica_ff r;
    float a = x < 0.0f ? -x : x;

    if (x != x)
        return x + x;
    if (a < 0x1p-12f)
        return __mica_tinyf(x);
    if (a > 0x1p26f) {
        a = 0x1.921fb6p+0f;
    } else {
        r = __mica_atanf_k(a, 1.0f);
        a = r.hi + r.lo;
    }
    return x < 0.0f ? -a : a;
}
