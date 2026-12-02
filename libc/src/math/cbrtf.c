/* cbrtf: the real cube root (C99 §7.12.7.1, F.9.4.1). |x| = m · 2^(3q + r) with m in [1, 2) and r in
   {0, 1, 2}; z = m · 2^r. A quadratic in m, fitted for this library by the Remez algorithm to 2^-10.6,
   times 2^(r/3) estimates cbrt z, and the estimate y is rounded to 8 bits so that y^3 is exact and so
   is the remainder z - y^3; with e = (z - y^3)/y^3, |e| < 2^-7, cbrt z = y (1 + e)^(1/3), whose binomial
   series to e^3 leaves under 2^-32. Then 2^q and the sign. A perfect cube is exact; ±0, ±∞ and NaN
   are themselves (docs/libc.md § The float forms). */
#include <math.h>
#include "__math.h"

static const float CBRT2[3] = { 1.0f, 0x1.428a3p+0f, 0x1.965feap+0f };
static const float TWO_R[3] = { 1.0f, 2.0f, 4.0f };

float cbrtf(float x)
{
    union __mica_fbits v;
    float m, y, e;
    int k, q, r;

    v.f = x;
    k = __MICA_FFIELD(v);
    if (x != x || x == 0.0f || k == 255)
        return x + x;
    if (!k) {
        v.f *= 0x1p24f;
        k = __MICA_FFIELD(v) - 24;
    }
    k += 300 - 127;
    q = k / 3 - 100;
    r = k % 3;
    v.u = (v.u & 0x7FFFFF) | 0x3F800000;
    m = v.f;
    v.f = (0x1.3e36fcp-1f + m * (0x1.c1fd2ap-2f + m * -0x1.ee233ep-5f)) * CBRT2[r];
    v.u = (v.u + 0x8000) & 0xFFFF0000;
    y = v.f;
    m *= TWO_R[r];
    e = (m - y * y * y) / (y * y * y);
    y += y * (e * (0x1.555556p-2f - e * (0x1.c71c72p-4f - e * 0x1.f9add4p-5f)));
    v.f = y;
    v.u += (unsigned long)q << 23;
    if (x < 0.0f)
        v.b[3] |= 0x80;
    return v.f;
}
