/* __mica_logk: log(z) as a pair, where hi + lo = z · 2^m and z lies in [0.75, 1.5), for a finite
   hi > 0 (docs/libc.md § Transcendental functions). Tang's table method (ACM TOMS 16(4), 1990): z's
   nearest point 1 + i/64 chooses c, a reciprocal of it with 13 bits (c = 1 for i = 0, so z near 1 loses
   nothing), and u = z c - 1 is exact as a pair, z being split so both products are exact. Then
   log z = -log c + log(1 + u) with |u| <= 0.0104: -log c from the table as a multiple of 2^-42 and the
   rest, and log(1 + u) = u - u^2/2 + u^3 P(u), P a minimax polynomial of degree 7 (error under 2^-73
   relative to u); u^2/2 is exact where it matters, u split again. The sum keeps some 2^-66 of
   log z, which pow needs. */
#include "__math.h"

/* c for z near 1 + i/64, i from -16 to 32: 4096/(1 + i/64) rounded, over 4096. */
static const float LOGC[49] = {
    0x1.555p+0f, 0x1.4e6p+0f, 0x1.47bp+0f, 0x1.414p+0f, 0x1.3b1p+0f, 0x1.352p+0f, 0x1.2f7p+0f,
    0x1.29ep+0f, 0x1.249p+0f, 0x1.1f7p+0f, 0x1.1a8p+0f, 0x1.15bp+0f, 0x1.111p+0f, 0x1.0c9p+0f,
    0x1.084p+0f, 0x1.041p+0f, 0x1.0p+0f, 0x1.f82p-1f, 0x1.f08p-1f, 0x1.e92p-1f, 0x1.e1ep-1f,
    0x1.daep-1f, 0x1.d42p-1f, 0x1.cd8p-1f, 0x1.c72p-1f, 0x1.c0ep-1f, 0x1.bacp-1f, 0x1.b4ep-1f,
    0x1.af2p-1f, 0x1.a98p-1f, 0x1.a42p-1f, 0x1.9ecp-1f, 0x1.99ap-1f, 0x1.948p-1f, 0x1.8fap-1f,
    0x1.8acp-1f, 0x1.862p-1f, 0x1.818p-1f, 0x1.7dp-1f, 0x1.78ap-1f, 0x1.746p-1f, 0x1.702p-1f,
    0x1.6c2p-1f, 0x1.682p-1f, 0x1.642p-1f, 0x1.606p-1f, 0x1.5cap-1f, 0x1.58ep-1f, 0x1.556p-1f
};

/* -log c: a multiple of 2^-42, and the double nearest the rest. */
static const double LOGL[49][2] = {
    {-0x1.268620f34d000p-2, -0x1.8f44b998bb50ep-44},
    {-0x1.117ee81dfe000p-2, -0x1.30f778a2e8cbdp-44},
    {-0x1.f99dc6c23a000p-3, -0x1.4097cf7425e4bp-43},
    {-0x1.d0fb7f2254000p-3, -0x1.e50ad4df9cc4dp-43},
    {-0x1.a926d3a4ac000p-3, -0x1.563650bd22a9cp-43},
    {-0x1.8230164c1a000p-3, -0x1.98dd68a5d0b48p-46},
    {-0x1.5c28060c46000p-3, -0x1.6ece374e0e858p-44},
    {-0x1.3643cad058000p-3, -0x1.1e18f2132dfd5p-44},
    {-0x1.1168e8127e000p-3, -0x1.93436f195cb75p-46},
    {-0x1.da6e7637c4000p-4, -0x1.a83eac951c1aap-46},
    {-0x1.9375e55594000p-4, -0x1.eddc37380c364p-44},
    {-0x1.4d1515b984000p-4, -0x1.e7182fd1c0a17p-43},
    {-0x1.08498b51e0000p-4, -0x1.cd899875409b6p-43},
    {-0x1.88729e70e8000p-5, -0x1.98dc9c25b59b9p-43},
    {-0x1.03d5d85e70000p-5, -0x1.f778960ed29cfp-44},
    {-0x1.01f5658730000p-6, -0x1.6107d26f92eb5p-44},
    {0.0, 0.0},
    {0x1.fbea8b13c0000p-7, 0x1.ec927b17e4e13p-50},
    {0x1.f7a9b16780000p-6, 0x1.42ad9271be7d7p-45},
    {0x1.766d923c20000p-5, 0x1.ff0a82f1c24c1p-46},
    {0x1.f0c30c1110000p-5, 0x1.8d44329dd20a0p-43},
    {0x1.345179b63c000p-4, 0x1.d4203d36150d0p-44},
    {0x1.6ef528c054000p-4, 0x1.515ce944c1a91p-43},
    {0x1.a956d3ecac000p-4, 0x1.e63794c02c4afp-44},
    {0x1.e2507702ac000p-4, 0x1.81da19feb776ep-43},
    {0x1.0d79e7cd48000p-3, 0x1.cb422847849e4p-44},
    {0x1.299d30c606000p-3, 0x1.d4d0079dc08d9p-44},
    {0x1.44f8b726f8000p-3, 0x1.df6a4432b9bb4p-44},
    {0x1.601b076e7a000p-3, 0x1.152d7d4dfc8e5p-44},
    {0x1.7b00916514000p-3, 0x1.28c501a7cc0d4p-43},
    {0x1.9509aa0044000p-3, 0x1.f1e675b4d35c6p-44},
    {0x1.af6895610c000p-3, 0x1.badf5dd0215b2p-43},
    {0x1.c8df7cb9a8000p-3, 0x1.eee42f58e1e6ep-44},
    {0x1.e2a877a6b2000p-3, 0x1.823817787081ap-44},
    {0x1.fb7d86eee2000p-3, 0x1.b8fe78c91fda1p-43},
    {0x1.0a504e97bb000p-2, 0x1.03094e6690c44p-44},
    {0x1.1661caecb9000p-2, 0x1.747000301daa3p-43},
    {0x1.22981fbef7000p-2, 0x1.2f5ef4fb53f93p-43},
    {0x1.2e9e2bce12000p-2, 0x1.4300c128d1dc2p-45},
    {0x1.3a71c56bb4000p-2, 0x1.18c46fb5a8848p-43},
    {0x1.4610bc29c5000p-2, 0x1.c2fa6c19de6e3p-43},
    {0x1.51d1d93104000p-2, 0x1.5b0faa20d9c8ep-44},
    {0x1.5d01dc49ff000p-2, 0x1.740ab8cfa5ed3p-45},
    {0x1.68518244cf000p-2, 0x1.61c8bfe22fc46p-43},
    {0x1.73c1800dc0000p-2, 0x1.9906dfbaa3b60p-43},
    {0x1.7e9883fa49000p-2, 0x1.fd7fcb3a1f944p-43},
    {0x1.898d38a893000p-2, 0x1.1f666071e2f57p-44},
    {0x1.94a0428036000p-2, 0x1.0e7bcb08c6b44p-44},
    {0x1.9f123f4bf6000p-2, 0x1.b44900af9200fp-43}
};

static const double PL[8] = {
    0x1.5555555555555p-2, -0x1.0000000000000p-2, 0x1.99999999a2dd4p-3,
    -0x1.5555555555605p-3, 0x1.249246cc7f032p-3, -0x1.ffffffd9fc6c5p-4,
    0x1.c781529f340bep-4, -0x1.99a819a9acbc1p-4
};

struct __mica_dd __mica_logk(double hi, double lo, int *m)
{
    struct __mica_dd r;
    union __mica_dbits v;
    double z, c, zh, uh, ul, h, l, hl, s1, e1, s2, e2;
    int e = 0, i;

    v.d = hi;
    if (!(v.b[7] & 0x7F) && !(v.b[6] & 0xF0)) {
        hi *= 0x1p54;
        lo *= 0x1p54;
        e = -54;
        v.d = hi;
    }
    e += (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1023;
    /* z = the significand, halved when it is 1.5 or more (bit 51 set). */
    v.b[7] = 0x3F;
    if (v.b[6] & 0x08) {
        v.b[6] = (unsigned char)((v.b[6] & 0x0F) | 0xE0);
        e++;
    } else {
        v.b[6] = (unsigned char)((v.b[6] & 0x0F) | 0xF0);
    }
    z = v.d;
    /* i = z · 64 rounded, less 64: the exponent field 1022 or 1023 raised by 6. */
    v.b[7] = 0x40;
    v.b[6] = (unsigned char)(v.b[6] - 0xA0);
    i = (int)(v.d + 0.5) - 48;
    c = (double)LOGC[i];
    __MICA_HI21(zh, z);
    __MICA_TWO_SUM(uh, ul, zh * c - 1, (z - zh) * c);
    if (lo != 0)
        ul += lo / hi * z * c;
    __MICA_HI21(h, uh);
    l = uh - h;
    hl = h * l + (l * l * 0.5 + uh * ul);
    __MICA_TWO_SUM(s1, e1, LOGL[i][0], uh);
    __MICA_TWO_SUM(s2, e2, s1, -(h * h * 0.5));
    __MICA_FAST_TWO_SUM(r.hi, r.lo, s2,
                      (((LOGL[i][1] + ul) - hl) + (uh * uh) * (uh * __mica_poly(uh, PL, 8))) + (e1 + e2));
    *m = e;
    return r;
}
