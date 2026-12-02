/* __mica_atanf_k: atan(a/b) as a pair for a >= 0, b > 0, never dividing a by b alone: the angle is
   atan c + atan u with c the nearest of 0, 1/2, 1, 2 and ∞ (the choice made on a against b times the
   tangents of the midpoints) and u = (a - c b)/(b + c a), or -b/a for ∞, numerator and denominator
   each summed exactly as a pair (c b and c a are exact) and divided as pairs, so |u| <= 0.2361. Then
   atan u = u + u^3 A(u^2), A a minimax polynomial of degree 3 fitted for this library by the Remez
   algorithm to 2^-30.4 of atan u, and atan c from a table of pairs. */
#include "__math.h"

static const float T[10] = {
    0x0p+0f, 0x0p+0f,
    0x1.dac67p-2f, 0x1.586ed4p-28f,
    0x1.921fb6p-1f, -0x1.777a5cp-26f,
    0x1.1b6e1ap+0f, -0x1.a28838p-25f,
    0x1.921fb6p+0f, -0x1.777a5cp-25f,
};

#define A3 -0x1.555556p-2f
#define A5 0x1.999b16p-3f
#define A7 -0x1.247474p-3f
#define A9 0x1.abe2f6p-4f

struct __mica_ff __mica_atanf_k(float a, float b)
{
    struct __mica_ff u, r;
    float nh, nl, dh, dl, c, z;
    int j;

    j = a < 0.2361f * b ? 0 : a < 0.7215f * b ? 1 : a < 1.3838f * b ? 2 : a < 4.2275f * b ? 3 : 4;
    if (j == 0) {
        u = __mica_div_ff(a, 0.0f, b, 0.0f);
    } else if (j == 4) {
        u = __mica_div_ff(-b, 0.0f, a, 0.0f);
    } else {
        c = j == 1 ? 0.5f : j == 2 ? 1.0f : 2.0f;
        __MICA_FTWO_SUM(nh, nl, a, -c * b);
        __MICA_FTWO_SUM(dh, dl, b, c * a);
        u = __mica_div_ff(nh, nl, dh, dl);
    }
    z = u.hi * u.hi;
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, T[2 * j], u.hi);
    r.lo += T[2 * j + 1] + (u.lo - u.lo * z) + u.hi * z * (A3 + z * (A5 + z * (A7 + z * A9)));
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, r.hi, r.lo);
    return r;
}
