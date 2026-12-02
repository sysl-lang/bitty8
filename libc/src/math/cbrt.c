/* cbrt: the real cube root (C99 §7.12.7.1, F.9.4.1). |x| = f · 2^(3q + r), f in [1, 2) and r 0 to 2,
   so cbrt |x| = 2^q · cbrt(f · 2^r). A minimax polynomial of degree 5 gives cbrt f to 2^-19 and a
   constant cbrt 2^r scales it; that estimate t is cut to 17 bits, so t^3 is exact, and one step of
   the binomial series finishes: cbrt(w) = t (1 + d)^(1/3), d = (w - t^3)/t^3 below 2^-15, to the d^3
   term (the next is under 2^-64). ±0, ±∞ and a NaN are themselves (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include "__math.h"

static const double CB[6] = {
    0x1.e53b9d3a04f8ep-2, 0x1.ac2cf60fa45a8p-1, -0x1.ddcc9492f41e2p-2,
    0x1.9b94cee4c1070p-3, -0x1.97bc5f275fe4bp-5, 0x1.5922f42dae6c2p-8
};

/* cbrt 1, cbrt 2, cbrt 4. */
static const double CBR[3] = { 1.0, 0x1.428a2f98d728bp+0, 0x1.965fea53d6e3dp+0 };

double cbrt(double x)
{
    union __mica_dbits v;
    double a, f, t, w, t3, d;
    int e = 0, r, q;

    if (x != x || x == 0 || x == HUGE_VAL || x == -HUGE_VAL)
        return x;
    a = x < 0 ? -x : x;
    v.d = a;
    if (!(v.b[7] & 0x7F) && !(v.b[6] & 0xF0)) {
        v.d = a * 0x1p54;
        e = -54;
    }
    e += (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1023;
    v.b[7] = 0x3F;
    v.b[6] = (unsigned char)(v.b[6] | 0xF0);
    f = v.d;
    r = (e % 3 + 3) % 3;
    q = (e - r) / 3;
    v.d = __mica_poly(f, CB, 6) * CBR[r];
    v.b[0] = 0;
    v.b[1] = 0;
    v.b[2] = 0;
    v.b[3] = 0;
    v.b[4] &= 0xF0;
    t = v.d;
    w = __mica_scale2(f, r);
    t3 = t * t * t;
    d = (w - t3) / t3;
    a = __mica_scale2(t + t * (d * (1.0 / 3 - d * (1.0 / 9 - d * (5.0 / 81)))), q);
    return x < 0 ? -a : a;
}
