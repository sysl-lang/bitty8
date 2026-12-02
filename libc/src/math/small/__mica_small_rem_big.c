/* __mica_small_rem_big: x = q · π/2 + r for a finite |x| from 2^20 · π/2 on, by Payne and Hanek's
   method in bytes. |x| = m · 2^e with m an integer of 53 bits; m · 2^k, k = e mod 8, leaves 2^(e - k)
   a power of 256, so the bytes of 2/π (T, 2/π = Σ T[i] · 256^-(i+1)) whose weight makes m 2^k · T[i] ·
   2^(e-k) a multiple of 256 are skipped, and x · 2/π mod 256 is the product of the 8 bytes of m 2^k
   with the next 25 of 2/π modulo 256^25: exact, its top byte the integer part (q its low two bits)
   and the other 24 the fraction, short of x · 2/π by under 2^-132. The fraction is rounded to the
   nearest quadrant (1 - f when f >= 1/2) and lies under 1/2 but never below 2^-62 — the binary64
   nearest a multiple of π/2, 6381956970095103 · 2^797, comes to 2^-60.9 of one — so its first 12
   bytes from the first nonzero one hold 89 good bits at least. Their product with π/2 to 2^-88, 12
   bytes too, is r; its first 12 bytes from the first nonzero one, two 48-bit integers each exactly a
   double, summed by a fast two-sum, are r[0] + r[1] to some 2^-86 of r, r[0] rounded; |r| is at most
   π/4. q mod 4 is answered (docs/libc.md § The small math tier). */
#include "__math.h"

#define N 25

/* Five zero bytes, then 2/π's first 145: enough for an x up to DBL_MAX, whose e - k is 968 = 8 ·
   121; the zeros stand for the bytes before 2/π's first, which a small e reaches. */
static const unsigned char T[150] = {
    0x00, 0x00, 0x00, 0x00, 0x00,
    0xA2, 0xF9, 0x83, 0x6E, 0x4E, 0x44, 0x15, 0x29, 0xFC, 0x27, 0x57, 0xD1, 0xF5, 0x34, 0xDD, 0xC0,
    0xDB, 0x62, 0x95, 0x99, 0x3C, 0x43, 0x90, 0x41, 0xFE, 0x51, 0x63, 0xAB, 0xDE, 0xBB, 0xC5, 0x61,
    0xB7, 0x24, 0x6E, 0x3A, 0x42, 0x4D, 0xD2, 0xE0, 0x06, 0x49, 0x2E, 0xEA, 0x09, 0xD1, 0x92, 0x1C,
    0xFE, 0x1D, 0xEB, 0x1C, 0xB1, 0x29, 0xA7, 0x3E, 0xE8, 0x82, 0x35, 0xF5, 0x2E, 0xBB, 0x44, 0x84,
    0xE9, 0x9C, 0x70, 0x26, 0xB4, 0x5F, 0x7E, 0x41, 0x39, 0x91, 0xD6, 0x39, 0x83, 0x53, 0x39, 0xF4,
    0x9C, 0x84, 0x5F, 0x8B, 0xBD, 0xF9, 0x28, 0x3B, 0x1F, 0xF8, 0x97, 0xFF, 0xDE, 0x05, 0x98, 0x0F,
    0xEF, 0x2F, 0x11, 0x8B, 0x5A, 0x0A, 0x6D, 0x1F, 0x6D, 0x36, 0x7E, 0xCF, 0x27, 0xCB, 0x09, 0xB7,
    0x4F, 0x46, 0x3F, 0x66, 0x9E, 0x5F, 0xEA, 0x2D, 0x75, 0x27, 0xBA, 0xC7, 0xEB, 0xE5, 0xF1, 0x7B,
    0x3D, 0x07, 0x39, 0xF7, 0x8A, 0x52, 0x92, 0xEA, 0x6B, 0xFB, 0x5F, 0xB1, 0x1F, 0x8D, 0x5D, 0x08,
    0x56
};

/* π/2 · 2^88, truncated. */
static const unsigned char PIO2[12] = {
    0x01, 0x92, 0x1F, 0xB5, 0x44, 0x42, 0xD1, 0x84, 0x69, 0x89, 0x8C, 0xC5
};

/* p = a · b mod 256^np: a of na bytes, least first; b of nb bytes, most first, b pointing at its
   least. */
static void mul(unsigned char *p, int np, const unsigned char *a, int na, const unsigned char *b, int nb)
{
    unsigned char *t;
    const unsigned char *u;
    unsigned c;
    int j;

    for (j = 0; j < np; j++)
        p[j] = 0;
    for (; na && np; na--, np--, a++, p++) {
        c = 0;
        t = p;
        u = b;
        for (j = 0; j < nb && j < np; j++) {
            c += *t + (unsigned)*a * *u--;
            *t++ = (unsigned char)c;
            c >>= 8;
        }
        if (j < np)
            *t = (unsigned char)c;
    }
}

/* The 48-bit integer p[-5..0] (p[0] its most significant byte) times ±2^(field - 1075), field a
   double's sign and exponent fields (sign · 2^11 + exponent): the integer in the six low bytes of
   w = ±2^(field - 1023), less w. */
static double chunk(const unsigned char *p, int field)
{
    union __mica_dbits v, w;
    int i;

    for (i = 5; i >= 0; i--) {
        v.b[i] = *p--;
        w.b[i] = 0;
    }
    v.b[6] = w.b[6] = (unsigned char)(field << 4);
    v.b[7] = w.b[7] = (unsigned char)(field >> 4);
    return v.d - w.d;
}

int __mica_small_rem_big(double x, double *r)
{
    union __mica_dbits v;
    unsigned char m[8], f[N], p[24], *t, *u, k;
    int e, q, neg, sign;
    double s, h;

    v.d = x;
    /* e + 1080, so that e mod 8 and (e - e mod 8)/8 come of a positive value */
    e = (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) + 5;
    v.b[6] = (unsigned char)((v.b[6] & 0x0F) | 0x10);
    sign = v.b[7] & 0x80;
    v.b[7] = 0;
    /* m · 2^(e mod 8), as the product with that power of two */
    for (k = 1, q = e & 7; q; q--)
        k <<= 1;
    mul(m, 8, v.b, 8, &k, 1);
    /* 2/π's bytes (e - e mod 8)/8 - 1 to (e - e mod 8)/8 + 23 of x's e, the last of weight 256^0 */
    mul(f, N, m, 8, T + (e >> 3) - 107, N);
    q = f[N - 1];
    neg = f[N - 2] & 0x80;
    if (neg) {
        /* 1 - f less 2^-192, far below what the product already left out */
        q++;
        for (t = f; t < f + N - 1; t++)
            *t = (unsigned char)~*t;
    }
    for (t = f + N - 2; !*t; t--)
        ;
    mul(p, 24, t - 11, 12, PIO2 + 11, 12);
    for (u = p + 23; !*u; u--)
        ;
    /* r = ±(p's integer from byte u - 5 · 256^(u - p - 5) + the next 48 bits) · 256^(t - f - 11 -
       (N - 1)) · 2^-88, the last but one factor the fraction's, negative when one of neg and x's
       sign is */
    e = ((neg ^ sign) << 4) + 1075 + 8 * ((int)(t - f) + (int)(u - p) - N - 26);
    s = chunk(u, e);
    h = chunk(u - 6, e - 48);
    r[0] = s + h;
    r[1] = h - (r[0] - s);
    return (sign ? -q : q) & 3;
}
