/* __mica_small_sqrt: sqrt(w) for w positive and normal, the square root of the small tier's functions,
   in place of sqrt's exact integer method (which links binary64's packing). w = m · 2^2k with m in
   [1, 4); a quadratic fitted for this library gives sqrt m to 2^-7.6 and three steps of Newton's
   iteration take it past 2^-60; then with f its top 21 bits, f^2 is exact, w - f^2 exact, and the root
   f + (w - f^2)/(s + f) is rounded once — correctly but in the rarest cases (docs/libc.md § The small
   math tier). */
#include "__math.h"

static const double Q[3] = { 0x1.097ffe046450fp-1, 0x1.0d512465985cbp-1, -0x1.43e9a06270ff1p-5 };

double __mica_small_sqrt(double w)
{
    union __mica_dbits v;
    double m, s, f;
    int e, i;

    v.d = w;
    e = (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1023;
    m = __mica_scale2(w, -(e & ~1));
    s = __mica_poly(m, Q, 3);
    for (i = 0; i < 3; i++)
        s = 0.5 * (s + m / s);
    s = __mica_scale2(s, (e & ~1) / 2);
    __MICA_HI21(f, s);
    return f + (w - f * f) / (s + f);
}
