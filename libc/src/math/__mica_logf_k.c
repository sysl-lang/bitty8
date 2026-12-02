/* __mica_logf_k: log(h + l) as a pair to some 2^-36 of it, the float functions' logarithm (docs/libc.md
   § The float forms). Tang's method: h = z · 2^m with z in [0.75, 1.5), c = C/128 an 8-bit reciprocal of
   the nearest point w/32 to z (25 entries, c = 1 near 1), and u = z c - 1, |u| <= 0.0229, found exactly
   as the 32-bit integer z's significand times C and split into a float and the float of what is left;
   l enters as l c 2^-m, summed into u exactly (ignored past 2^126, where it is far below the result's
   last bit). Then
   log(h + l) = m log 2 - log c + log(1 + u), log 2 split as L1, of 16 bits so m L1 is exact, and L2;
   -log c from the table as a pair; log(1 + u) = u - u^2/2 + u^3 Q(u) with u^2 = u1^2 + (u - u1)(u + u1),
   u1 u's top 12 bits, so u1^2/2 is exact, and Q fitted for this library by the Remez algorithm to
   2^-37.5 of log(1 + u). The leading terms are summed exactly, the small ones after. */
#include "__math.h"

static const unsigned char C[25] = {
    171, 164, 158, 152, 146, 141, 137, 132, 128, 124, 120, 117, 114, 111, 108, 105, 102, 100, 98, 95,
    93, 91, 89, 87, 85,
};

static const float T[50] = {
    -0x1.2895a2p-2f, 0x1.842f2cp-27f,
    -0x1.fb9186p-3f, -0x1.abc7c6p-28f,
    -0x1.af3c94p-3f, -0x1.d017fep-28f,
    -0x1.5ff308p-3f, 0x1.eb0d86p-28f,
    -0x1.0d77e8p-3f, 0x1.97b8d4p-30f,
    -0x1.8c345ep-4f, 0x1.39cc9cp-29f,
    -0x1.16536ep-4f, -0x1.d46f5cp-29f,
    -0x1.f829bp-6f, -0x1.cf066p-31f,
    0x0p+0f, 0x0p+0f,
    0x1.0415d8p-5f, 0x1.3ce888p-30f,
    0x1.08598cp-4f, -0x1.4c38cp-29f,
    0x1.700d3p-4f, 0x1.5d581cp-29f,
    0x1.da7276p-4f, 0x1.c22352p-31f,
    0x1.23d712p-3f, 0x1.49384p-28f,
    0x1.5bf406p-3f, 0x1.6a87b6p-28f,
    0x1.95a5aep-3f, -0x1.847f4p-30f,
    0x1.d1038p-3f, -0x1.b3543p-28f,
    0x1.f991c6p-3f, 0x1.96767p-28f,
    0x1.1178e8p-2f, 0x1.13f23ep-29f,
    0x1.314f1ep-2f, 0x1.d35ce4p-30f,
    0x1.4718dcp-2f, 0x1.38e20ep-29f,
    0x1.5d5bdep-2f, -0x1.4d41ap-31f,
    0x1.741d88p-2f, -0x1.27308ap-27f,
    0x1.8b639ap-2f, 0x1.1165bep-27f,
    0x1.a3344p-2f, 0x1.127d3cp-29f,
};

#define L1 0x1.62e4p-1f
#define L2 0x1.7f7d1cp-20f
#define Q0 0x1.555554p-2f
#define Q1 -0x1.fffffcp-3f
#define Q2 0x1.99de2ep-3f
#define Q3 -0x1.559158p-3f

struct __mica_ff __mica_logf_k(float h, float l)
{
    union __mica_fbits v, p;
    struct __mica_ff r;
    unsigned long z;
    long d;
    float u, du, u1, s, e1, e2, e3, sc, fm;
    int m, k;

    v.f = h;
    m = __MICA_FFIELD(v);
    if (!m) {
        v.f = h * 0x1p25f;
        l *= 0x1p25f;
        m = __MICA_FFIELD(v) - 25;
    }
    z = (v.u & 0x7FFFFF) | 0x800000;
    m -= 127;
    if (z >= 0xC00000) {
        m++;
        k = (int)((z + 0x40000) >> 19) - 24;
        d = (long)(z * C[k] - 0x80000000);
        sc = 0x1p-31f;
    } else {
        k = (int)((z + 0x20000) >> 18) - 24;
        d = (long)(z * C[k] - 0x40000000);
        sc = 0x1p-30f;
    }
    u = (float)d;
    d -= (long)u;
    u *= sc;
    du = (float)d * sc;
    if (l != 0.0f && m > -127 && m < 127) {
        p.u = (unsigned long)(127 - m) << 23;
        __MICA_FTWO_SUM(u, du, u, du + l * (float)C[k] * 0x1p-7f * p.f);
    }
    fm = (float)m;
    __MICA_HI12(u1, u);
    __MICA_FFAST_TWO_SUM(s, e1, fm * L1, T[2 * k]);
    __MICA_FFAST_TWO_SUM(s, e2, s, u);
    __MICA_FFAST_TWO_SUM(s, e3, s, -0.5f * u1 * u1);
    __MICA_FFAST_TWO_SUM(r.hi, r.lo, s, (e1 + e2 + e3) + (fm * L2 + T[2 * k + 1]) + du * (1.0f - u) -
        0.5f * (u - u1) * (u + u1) + u * u * u * (Q0 + u * (Q1 + u * (Q2 + u * Q3))));
    return r;
}
