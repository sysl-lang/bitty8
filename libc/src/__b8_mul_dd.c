/* __b8_mul_dd: a · b as a pair (docs/libc.md § Transcendental functions). Each factor is split into
   its top 21 bits and the 32 below (Dekker's product, the split made by clearing bits rather than
   by Veltkamp's multiplication): the top parts' product and the two cross products are exact, the
   product of the low parts is rounded, and their sum falls some 2^-72 short of a · b at worst. */
#include "__math.h"

struct __b8_dd __b8_mul_dd(double a, double b)
{
    struct __b8_dd r;
    double ah, al, bh, bl;

    __B8_HI21(ah, a);
    al = a - ah;
    __B8_HI21(bh, b);
    bl = b - bh;
    __B8_FAST_TWO_SUM(r.hi, r.lo, ah * bh, (ah * bl + al * bh) + al * bl);
    return r;
}
