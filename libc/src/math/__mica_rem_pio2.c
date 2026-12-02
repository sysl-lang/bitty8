/* __mica_rem_pio2: x = q · π/2 + r for a finite |x| > π/4, |r| <= π/4: q mod 4, and r as a pair
   (docs/libc.md § Transcendental functions). Below 2^16, Cody and Waite's reduction; beyond, Payne and
   Hanek's (SIGNUM Newsletter 18(1), 1983) in integers: x = m · 2^E with m an integer of 53 bits, and x · 2/π mod 4
   needs only the bits of 2/π from the one worth 2^(1-E) down, those above giving multiples of 4. A
   window of 192 of them, byte-aligned, times m is exact; its units bit and the one above are q, the
   bits below the fraction. A fraction of 1/2 or more rounds q up and leaves 1 - fraction, negated.
   The window keeps the fraction to 2^-130, and the double nearest a multiple of π/2 is no closer to
   it than 2^-61, so r keeps its precision; its top 53 bits and the next 64, times π/2 as a pair,
   give r. */
#include "__math.h"

#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54
#define INV_PIO2 0x1.45f306dc9c883p-1
#define PIO2_1 0x1.921fb544p+0
#define PIO2_2 0x1.0b4611a6p-34
#define PIO2_3 0x1.3198a2ep-69
#define PIO2_4 0x1.b839a252049c1p-104

/* 2/π: its binary digits from 2^-1 on, eight to a byte, the first byte the most significant. */
static const unsigned char TWO_OVER_PI[146] = {
    0xA2, 0xF9, 0x83, 0x6E, 0x4E, 0x44, 0x15, 0x29, 0xFC, 0x27, 0x57, 0xD1,
    0xF5, 0x34, 0xDD, 0xC0, 0xDB, 0x62, 0x95, 0x99, 0x3C, 0x43, 0x90, 0x41,
    0xFE, 0x51, 0x63, 0xAB, 0xDE, 0xBB, 0xC5, 0x61, 0xB7, 0x24, 0x6E, 0x3A,
    0x42, 0x4D, 0xD2, 0xE0, 0x06, 0x49, 0x2E, 0xEA, 0x09, 0xD1, 0x92, 0x1C,
    0xFE, 0x1D, 0xEB, 0x1C, 0xB1, 0x29, 0xA7, 0x3E, 0xE8, 0x82, 0x35, 0xF5,
    0x2E, 0xBB, 0x44, 0x84, 0xE9, 0x9C, 0x70, 0x26, 0xB4, 0x5F, 0x7E, 0x41,
    0x39, 0x91, 0xD6, 0x39, 0x83, 0x53, 0x39, 0xF4, 0x9C, 0x84, 0x5F, 0x8B,
    0xBD, 0xF9, 0x28, 0x3B, 0x1F, 0xF8, 0x97, 0xFF, 0xDE, 0x05, 0x98, 0x0F,
    0xEF, 0x2F, 0x11, 0x8B, 0x5A, 0x0A, 0x6D, 0x1F, 0x6D, 0x36, 0x7E, 0xCF,
    0x27, 0xCB, 0x09, 0xB7, 0x4F, 0x46, 0x3F, 0x66, 0x9E, 0x5F, 0xEA, 0x2D,
    0x75, 0x27, 0xBA, 0xC7, 0xEB, 0xE5, 0xF1, 0x7B, 0x3D, 0x07, 0x39, 0xF7,
    0x8A, 0x52, 0x92, 0xEA, 0x6B, 0xFB, 0x5F, 0xB1, 0x1F, 0x8D, 0x5D, 0x08,
    0x56, 0x03
};

/* The byte of p at index i, zero outside it. */
static unsigned char at(const unsigned char *p, int i)
{
    return i >= 0 && i < 32 ? p[i] : 0;
}

/* The 64 bits of the little-endian integer p from bit top down, zeros below bit 0; top >= 0. */
static unsigned long long bits64(const unsigned char *p, int top)
{
    unsigned long long r = 0;
    int low = top - 63 + 64, i, s;

    /* low = the lowest bit's index plus 64, so that it is never negative. */
    s = low & 7;
    low = (low >> 3) - 8;
    for (i = 7; i >= 0; i--)
        r = r << 8 | at(p, low + i);
    if (s)
        r = r >> s | (unsigned long long)at(p, low + 8) << (64 - s);
    return r;
}

int __mica_rem_pio2(double x, struct __mica_dd *r)
{
    union __mica_dbits v;
    struct __mica_dd h;
    unsigned char m[7], p[32];
    unsigned long acc = 0;
    unsigned long long top;
    long kl;
    double fhi, flo, rh, rl;
    int e, b0, u, i, k, q, neg = 0, nb, borrow;

    if (x < 0x1p16 && x > -0x1p16) {
        /* Cody and Waite: k = x · 2/π rounded, π/2 in four parts, the first three of 33 bits so k
           times each is exact for k below 2^16, and x - k P1 exact; the rest summed as a pair. Over
           this range no double is nearer a multiple of π/2 than 2^-60.5 (at 45.553093477052, k = 29),
           and the parts carry π/2 to 2^-150. */
        rh = x * INV_PIO2;
        kl = (long)(rh >= 0 ? rh + 0.5 : rh - 0.5);
        rh = (double)kl;
        __MICA_TWO_SUM(fhi, flo, x - rh * PIO2_1, -(rh * PIO2_2));
        __MICA_TWO_SUM(fhi, rl, fhi, -(rh * PIO2_3));
        __MICA_FAST_TWO_SUM(r->hi, r->lo, fhi, (flo + rl) - rh * PIO2_4);
        return (int)(kl & 3);
    }
    v.d = x;
    e = (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1075;
    for (i = 0; i < 6; i++)
        m[i] = v.b[i];
    m[6] = (unsigned char)((v.b[6] & 0x0F) | 0x10);
    b0 = e - 1 > 1 ? (e - 2) >> 3 : 0;
    /* p = m · the window, column by column; the window's byte j (little-endian) is
       TWO_OVER_PI[b0 + 23 - j]. */
    for (k = 0; k < 31; k++) {
        for (i = k > 23 ? k - 23 : 0; i <= k && i < 7; i++)
            acc += (unsigned)m[i] * TWO_OVER_PI[b0 + 23 - (k - i)];
        p[k] = (unsigned char)acc;
        acc >>= 8;
    }
    p[31] = (unsigned char)acc;
    u = 8 * b0 + 192 - e;
    q = (p[u >> 3] >> (u & 7) & 1) | (p[(u + 1) >> 3] >> ((u + 1) & 7) & 1) << 1;
    /* Keep the bits below u: the fraction. */
    p[u >> 3] &= (unsigned char)((1 << (u & 7)) - 1);
    for (i = (u >> 3) + 1; i < 32; i++)
        p[i] = 0;
    if (p[(u - 1) >> 3] >> ((u - 1) & 7) & 1) {
        q++;
        neg = 1;
        /* 2^u - fraction, in place. */
        borrow = 0;
        for (i = 0; i <= (u - 1) >> 3; i++) {
            k = -p[i] - borrow;
            p[i] = (unsigned char)k;
            borrow = k < 0;
        }
        p[u >> 3] &= (unsigned char)((1 << (u & 7)) - 1);
    }
    /* nb = the fraction's bit length. */
    for (i = (u - 1) >> 3; i > 0 && !p[i]; i--)
        ;
    for (nb = 8 * i + 8; nb > 8 * i && !(p[i] >> ((nb - 1) & 7) & 1); nb--)
        ;
    if (nb == 8 * i) {
        r->hi = 0;
        r->lo = 0;
    } else {
        top = bits64(p, nb - 1);
        fhi = __mica_scale2((double)(top >> 11), nb - 53 - u);
        top = nb > 53 ? bits64(p, nb - 54) : 0;
        flo = top ? __mica_scale2((double)top, nb - 117 - u) : 0;
        h = __mica_mul_dd(fhi, PIO2_HI);
        __MICA_FAST_TWO_SUM(rh, rl, h.hi, h.lo + (fhi * PIO2_LO + flo * PIO2_HI));
        if (neg != (x < 0)) {
            rh = -rh;
            rl = -rl;
        }
        r->hi = rh;
        r->lo = rl;
    }
    if (x < 0)
        q = 4 - q;
    return q & 3;
}
