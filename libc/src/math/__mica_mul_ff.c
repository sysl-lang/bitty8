/* __mica_mul_ff: a · b as an exact pair (Dekker's product): each factor split into its top 12 bits and
   the 12 below, every partial product exact, the error of the rounded product summed from them. */
#include "__math.h"

struct __mica_ff __mica_mul_ff(float a, float b)
{
    struct __mica_ff r;
    float a1, a2, b1, b2;

    __MICA_HI12(a1, a);
    __MICA_HI12(b1, b);
    a2 = a - a1;
    b2 = b - b1;
    r.hi = a * b;
    r.lo = ((a1 * b1 - r.hi) + a1 * b2 + a2 * b1) + a2 * b2;
    return r;
}
