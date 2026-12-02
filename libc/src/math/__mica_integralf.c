/* __mica_integralf: the float x rounded to an integral value by mode, as __mica_integral: 0 toward zero
   (truncf), 1 down (floorf), 2 up (ceilf), 3 to nearest with halfway cases away from zero (roundf), 4
   to nearest with halfway cases to even (rintf, nearbyintf). Done on the bits in 32-bit integers, so
   exact; the result keeps x's sign, a zero's too, and an integral value, an infinity or a NaN is x
   itself (C99 §7.12.9, F.9.6). */
#include "__math.h"

float __mica_integralf(float x, int mode)
{
    union __mica_fbits v;
    unsigned long mask, rest, half, one;
    int field, neg, up;

    v.f = x;
    field = __MICA_FFIELD(v);
    if (field >= 150)
        return x;
    neg = v.b[3] >> 7;
    if (field < 127) {
        /* |x| < 1: the result is 0 or 1, with x's sign. */
        if (!(v.u << 1))
            return x;
        up = mode == 1 ? neg : mode == 2 ? !neg : mode == 3 ? field == 126 : mode == 4 ? field == 126 && (v.u & 0x7FFFFF) : 0;
        v.u = (neg ? __MICA_FSIGN : 0) | (up ? 0x3F800000 : 0);
        return v.f;
    }
    /* The bits below the units place go; rounding up adds a unit, a carry moving into the exponent. */
    one = (unsigned long)1 << (150 - field);
    mask = one - 1;
    rest = v.u & mask;
    if (!rest)
        return x;
    half = one >> 1;
    v.u &= ~mask;
    up = mode == 1 ? neg : mode == 2 ? !neg : mode == 3 ? rest >= half : mode == 4 ? rest > half || (rest == half && (v.u & one)) : 0;
    if (up)
        v.u += one;
    return v.f;
}
