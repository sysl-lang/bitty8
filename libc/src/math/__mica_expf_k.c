/* __mica_expf_k: e^(h + l) = (hi + lo) · 2^n, the float functions' exponential (docs/libc.md § The float
   forms). Tang's method at an eighth: h + l = k · log 2/8 + r with k the nearest integer, log 2/8
   split as C1, of 12 bits so that k · C1 and h - k · C1 are exact, and C2; e^r - 1 = r + r^2 (1/2 +
   r (c3 + r c4)), fitted for this library by the Remez algorithm on |r| <= 0.0435 to 2^-32.3
   absolutely; and 2^(j/8) for j = k mod 8 from a table of pairs. hi is the table's entry and
   lo = hi · (e^r - 1) + the entry's low part. */
#include "__math.h"

static const float T[16] = {
    0x1p+0f, 0x0p+0f,
    0x1.172b84p+0f, -0x1.c15742p-27f,
    0x1.306fep+0f, 0x1.4636e2p-25f,
    0x1.4bfdaep+0f, -0x1.593abcp-25f,
    0x1.6a09e6p+0f, 0x1.9fcef4p-26f,
    0x1.8ace54p+0f, 0x1.15506ep-27f,
    0x1.ae89fap+0f, -0x1.a94b14p-26f,
    0x1.d5818ep+0f, -0x1.822dbcp-27f,
};

#define INV 0x1.715476p+3f
#define C1 0x1.62ep-4f
#define C2 0x1.0bfbe8p-18f
#define P3 0x1.555c8p-3f
#define P4 0x1.55482ep-5f

struct __mica_ff __mica_expf_k(float h, float l, int *n)
{
    union __mica_fbits v;
    struct __mica_ff res;
    float r;
    int k;

    v.f = h * INV + 0x1.8p23f;
    k = (int)(v.u - 0x4B400000) + 4096;
    v.f -= 0x1.8p23f;
    r = ((h - v.f * C1) - v.f * C2) + l;
    *n = (k >> 3) - 512;
    k = (k & 7) << 1;
    res.hi = T[k];
    res.lo = T[k] * (r + r * r * (0.5f + r * (P3 + r * P4))) + T[k + 1];
    return res;
}
