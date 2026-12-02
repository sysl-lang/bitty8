/* tan, small tier (C99 §7.12.4.7, F.9.1.7): x reduced by __mica_small_rem_pio2 to r in [-π/4, π/4],
   then t = tan r = r + r^3 T(r^2), T a minimax polynomial of degree 14 fitted for this library
   (relative error 2^-59.9 of the tangent), the reduction's remainder and the sum's rounding error kept
   for -1/t in an odd quadrant, which one correction step takes in. ±0 is ±0, a tiny x itself; ±∞
   is a NaN with EDOM, and so is every |x| from 2^20 · π/2 on, whose reduction needs more of π than the
   tier carries (docs/libc.md § The small math tier). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define PIO4 0x1.921fb54442d18p-1
#define BOUND 0x1.921fb54442d18p+20

static const double T[15] = {
    0x1.5555555555558p-2, 0x1.1111111110b36p-3, 0x1.ba1ba1ba84175p-5, 0x1.664f4867e3bcdp-6,
    0x1.226e394fc688bp-7, 0x1.d6d314929f82fp-9, 0x1.7daf469d6d955p-10, 0x1.34d14120e68dap-11,
    0x1.fe138dfcefd90p-13, 0x1.63d330c8b7974p-14, 0x1.10ab3085f7481p-14, -0x1.811c95cff9cd7p-16,
    0x1.85f07ed29e642p-15, -0x1.85fb80418a17ep-16, 0x1.415adb0e48fbbp-17
};

double tan(double x)
{
    union __mica_dbits v;
    double r[2], z, w, t, c;
    int q = 0;

    if (x != x)
        return x;
    if (x >= BOUND || x <= -BOUND) {
        errno = EDOM;
        v.u = __MICA_DNAN;
        return v.d;
    }
    if (x < 0x1p-27 && x > -0x1p-27)
        return __mica_tiny(x);
    r[0] = x;
    r[1] = 0;
    if (x > PIO4 || x < -PIO4)
        q = __mica_small_rem_pio2(x, r);
    z = r[0] * r[0];
    w = r[0] * z * __mica_poly(z, T, 15) + r[1] * (1 + z);
    t = r[0] + w;
    if (!(q & 1))
        return t;
    /* -1/(t + c), c what the sum's rounding took */
    c = w - (t - r[0]);
    t = -1 / t;
    return t + t * t * c;
}
