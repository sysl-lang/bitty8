/* __mica_div_ff: (nh + nl) / (dh + dl) as a pair: both pairs normalized first (|lo| within half an ulp
   of hi), q = nh · (1/dh), then the remainder nh - q dh exact (the product a pair, its difference
   from nh exact as they are close), less q dl, plus nl, times 1/dh again for the correction. */
#include "__math.h"

struct __mica_ff __mica_div_ff(float nh, float nl, float dh, float dl)
{
    struct __mica_ff r, p;
    float inv;

    __MICA_FFAST_TWO_SUM(nh, nl, nh, nl);
    __MICA_FFAST_TWO_SUM(dh, dl, dh, dl);
    inv = 1.0f / dh;
    r.hi = nh * inv;
    p = __mica_mul_ff(r.hi, dh);
    r.lo = (((nh - p.hi) - p.lo) + nl - r.hi * dl) * inv;
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, r.hi, r.lo);
    return r;
}
