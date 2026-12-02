/* __mica_rem_pio2f: x = q · π/2 + r for a finite float x >= π/4, by Payne and Hanek's method in bytes:
   x = M · 2^s, M of 24 bits, and x · 2/π mod 4 is M times a 104-bit window of 2/π's bits starting at
   the byte holding the bit worth 2^1 against M (bits above it add multiples of 4), every product
   exact, the window's end leaving under 2^-71. The two bits above the binary point are q, the 64
   below the fraction, rounded to the nearest integer; the fraction is normalized and made a pair,
   then times π/2 as a pair. No float is nearer a multiple of π/2 than 2^-29.2 (0x1.f37c8ap+95), so
   the fraction keeps at least 34 bits of r. */
#include "__math.h"

/* 2/π's first 200 bits, the most significant first. */
static const unsigned char TWO_PI[25] = {
    0xA2, 0xF9, 0x83, 0x6E, 0x4E, 0x44, 0x15, 0x29, 0xFC, 0x27, 0x57, 0xD1, 0xF5, 0x34, 0xDD, 0xC0,
    0xDB, 0x62, 0x95, 0x99, 0x3C, 0x43, 0x90, 0x41, 0xFE,
};

#define PIO2_HI 0x1.921fb6p+0f
#define PIO2_LO -0x1.777a5cp-25f

/* The 32 bits of p from bit o up. */
static unsigned long bits32(const unsigned char *p, int o)
{
    int k = o >> 3, b = o & 7;
    unsigned long v = p[k] | (unsigned long)p[k + 1] << 8 | (unsigned long)p[k + 2] << 16 |
        (unsigned long)p[k + 3] << 24;

    v >>= b;
    if (b)
        v |= (unsigned long)p[k + 4] << (32 - b);
    return v;
}

int __mica_rem_pio2f(float x, struct __mica_ff *r)
{
    union __mica_fbits v, sc;
    unsigned char p[18], m[3];
    unsigned long fh, fl;
    unsigned t;
    float a;
    int s, start, frac, i, j, q, e = 0, neg = 0;

    v.f = x;
    s = __MICA_FFIELD(v) - 150;
    m[0] = v.b[0];
    m[1] = v.b[1];
    m[2] = v.b[2] | 0x80;
    start = s > 2 ? (s - 2) >> 3 : 0;
    frac = 8 * start + 104 - s;
    for (i = 0; i < 18; i++)
        p[i] = 0;
    for (i = 0; i < 13; i++) {
        t = 0;
        for (j = 0; j < 3; j++) {
            t = (unsigned)TWO_PI[start + 12 - i] * m[j] + p[i + j] + (t >> 8);
            p[i + j] = (unsigned char)t;
        }
        p[i + 3] = (unsigned char)(t >> 8);
    }
    q = (p[frac >> 3] >> (frac & 7) | p[(frac >> 3) + 1] << (8 - (frac & 7))) & 3;
    fh = bits32(p, frac - 32);
    fl = bits32(p, frac - 64);
    if (fh & 0x80000000) {
        q++;
        neg = 1;
        fl = -fl;
        fh = ~fh + (fl == 0);
    }
    while (!(fh & 0x80000000) && e < 40) {
        fh = fh << 1 | fl >> 31;
        fl <<= 1;
        e++;
    }
    sc.u = (unsigned long)(95 - e) << 23;
    a = (float)(fh & 0xFFFFFF00) * sc.f;
    *r = __mica_mul_ff(a, PIO2_HI);
    r->lo += a * PIO2_LO + ((float)(fh & 0xFF) + (float)fl * 0x1p-32f) * sc.f * PIO2_HI;
    __MICA_FFAST_TWO_SUM(r->hi, r->lo, r->hi, r->lo);
    if (neg) {
        r->hi = -r->hi;
        r->lo = -r->lo;
    }
    return q & 3;
}
