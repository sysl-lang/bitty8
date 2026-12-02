/* __mica_sqrt_ff: sqrt(vh + vl) as a pair: s = sqrtf(vh) correctly rounded, then once corrected by the
   remainder vh - s^2 + vl, s^2 an exact pair, over 2s; sqrt(0) is 0. */
#include <math.h>
#include "__math.h"

struct __mica_ff __mica_sqrt_ff(float vh, float vl)
{
    struct __mica_ff r, p;

    r.hi = sqrtf(vh);
    r.lo = 0.0f;
    if (vh == 0.0f)
        return r;
    p = __mica_mul_ff(r.hi, r.hi);
    r.lo = ((vh - p.hi) - p.lo + vl) / (2.0f * r.hi);
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, r.hi, r.lo);
    return r;
}
