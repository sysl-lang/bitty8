/* __mica_integral: x rounded to an integral value, by mode: 0 toward zero (trunc), 1 down (floor), 2 up
   (ceil), 3 to nearest with halfway cases away from zero (round), 4 to nearest with halfway cases to
   even (rint, nearbyint). Done on the bits, so exact; the result keeps x's sign, a zero's too, and an
   integral value, an infinity or a NaN is x itself (C99 §7.12.9, F.9.6). */
#include "__fp.h"

double __mica_integral(double x, int mode)
{
    union __mica_dbits v;
    unsigned long long mask, rest, half, one;
    int field, neg, up;

    v.d = x;
    field = __MICA_DFIELD(v.u);
    if (field >= 1075)
        return x;
    neg = v.b[7] >> 7;
    if (field < 1023) {
        /* |x| < 1: the result is 0 or 1, with x's sign. */
        if (!(v.u << 1))
            return x;
        up = mode == 1 ? neg : mode == 2 ? !neg : mode == 3 ? field == 1022 : mode == 4 ? field == 1022 && (v.u & __MICA_DFRAC) : 0;
        v.u = (neg ? __MICA_DSIGN : 0) | (up ? 0x3FF0000000000000ull : 0);
        return v.d;
    }
    /* The bits below the units place go; rounding up adds a unit, a carry moving into the exponent. */
    one = 1ull << (1075 - field);
    mask = one - 1;
    rest = v.u & mask;
    if (!rest)
        return x;
    half = one >> 1;
    v.u &= ~mask;
    up = mode == 1 ? neg : mode == 2 ? !neg : mode == 3 ? rest >= half : mode == 4 ? rest > half || (rest == half && (v.u & one)) : 0;
    if (up)
        v.u += one;
    return v.d;
}
