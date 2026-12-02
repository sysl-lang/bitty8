/* __mica_small_ylogx: y · log x as a pair, for x positive and finite — the one logarithm of the small
   tier carried beyond a double, which pow and the gamma functions need: an error in y log x of ε is
   one of ε relative in e^(y log x), and y log x reaches 745. Tang's method: x = z · 2^m with z in
   [31/32, 63/32), c a 21-bit reciprocal of the nearest 1 + j/16 (c = 1 for j = 0), so u = z c - 1 is at
   most 0.0316. u is a + b with a its top 21 bits, found exactly from z's split into 21 bits and the
   rest, each product with c exact; then log(1 + a) = a - a^2/2 + a^3 P(a), a^2 exact and its sum with a
   a pair, P a minimax polynomial of degree 8 fitted for this library (its error 2^-65.1 of |a|), and
   log(1 + u) = log(1 + a) + b' - b'^2/2, b' = b/(1 + a). -log c is a table's pair whose first part lies
   on log 2's first part's grid of 2^-42, so m log 2 + that is exact and the sum is a pair to some
   2^-65 of the logarithm, multiplied by y with each factor split into 21 bits and the rest
   (docs/libc.md § The small math tier). */
#include "__math.h"

#define LN2_1 0x1.62e42fefa3800p-1
#define LN2_2 0x1.ef35793c76730p-45

static const double P[9] = {
    0x1.5555555555555p-2, -0x1.ffffffffffebdp-3, 0x1.99999999994fdp-3, -0x1.55555557d5b4ep-3,
    0x1.249249299443ap-3, -0x1.ffffcb5494f11p-4, 0x1.c71c2720e0379p-4, -0x1.9a7bb86e00e23p-4,
    0x1.75589b2419f8bp-4
};

/* c_j, then -log c_j as hi, a multiple of 2^-42, and lo, for j = 1 to 15. */
static const double C[45] = {
    0x1.e1e1e00000000p-1, 0x1.c71c700000000p-1, 0x1.af28600000000p-1, 0x1.9999900000000p-1,
    0x1.8618600000000p-1, 0x1.745d100000000p-1, 0x1.642c800000000p-1, 0x1.5555500000000p-1,
    0x1.47ae100000000p-1, 0x1.3b13b00000000p-1, 0x1.2f68400000000p-1, 0x1.2492400000000p-1,
    0x1.1a7b900000000p-1, 0x1.1111100000000p-1, 0x1.0842100000000p-1,
    0x1.f0a32c0118000p-5, 0x1.e27086e2b0000p-4, 0x1.5ff33f0a7a000p-3, 0x1.c8ffac79aa000p-3,
    0x1.1675cebaba000p-2, 0x1.4618d021c6000p-2, 0x1.739d8f6bbd000p-2, 0x1.9f324ecbfa000p-2,
    0x1.c8ff8a79aa000p-2, 0x1.f128f9faf0000p-2, 0x1.0be7424253000p-1, 0x1.1e8605e704800p-1,
    0x1.307d7e34f1000p-1, 0x1.41d9008467000p-1, 0x1.52a2d365bc800p-1,
    -0x1.c599e828be3e6p-45, -0x1.9342c2a455591p-45, 0x1.3c8ad0cb5ddecp-51, 0x1.90d624ec0fca8p-46,
    0x1.8b80e7374ab1ap-44, 0x1.e27d15e5e284fp-46, 0x1.034e73d0d4b01p-45, -0x1.6d0351074d0aep-44,
    -0x1.1594f5a54d964p-44, 0x1.c32cd726419a2p-44, 0x1.856d8484ce2e1p-46, -0x1.97e0ff28821b6p-44,
    0x1.510fde3fa65e5p-44, 0x1.5f323263b6cf9p-44, -0x1.2888c41afdca8p-44
};

struct __mica_dd __mica_small_ylogx(double x, double y)
{
    union __mica_dbits v;
    struct __mica_dd r;
    double z, h, c = 1, g = 0, l = 0, p, a, b, s;
    int m = 0, j;

    v.d = x;
    if (!(v.b[7] & 0x7F) && !(v.b[6] & 0xF0)) {
        v.d = x * 0x1p54;
        m = -54;
    }
    m += (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1023;
    v.b[7] = 0x3F;
    v.b[6] = (unsigned char)(v.b[6] | 0xF0);
    if (v.d >= 1.96875) {
        v.b[6] &= 0xEF;
        m++;
    }
    z = v.d;
    j = (int)(z * 16 - 15.5);
    if (j) {
        c = C[j - 1];
        g = C[j + 14];
        l = C[j + 29];
    }
    s = m;
    g += s * LN2_1;
    l += s * LN2_2;
    /* u = p + (z - h) c = a + b, p = h c - 1 exact */
    __MICA_HI21(h, z);
    p = h * c - 1;
    z = (z - h) * c;
    __MICA_HI21(a, p + z);
    b = ((p - a) + z) / (1 + a);
    __MICA_FAST_TWO_SUM(h, s, a, -0.5 * (a * a));
    l += a * a * a * __mica_poly(a, P, 9) + (b - 0.5 * (b * b)) + s;
    __MICA_FAST_TWO_SUM(h, p, g, h);
    l += p;
    /* y (h + l), y and h split */
    __MICA_HI21(a, y);
    __MICA_HI21(s, h);
    b = y - a;
    p = h - s;
    __MICA_FAST_TWO_SUM(r.hi, r.lo, a * s, (a * p + b * s) + (b * p + y * l));
    return r;
}
