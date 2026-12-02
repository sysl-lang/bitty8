/* __mica_atan_k: atan(t) as a pair for t = th + tl in [0, 1] within 1/32 of c = j/16 (docs/libc.md
   § Transcendental functions): atan t = atan c + atan u, u = (t - c)/(1 + t c) formed as a pair
   (t - c exact, t c exact by splitting t, the quotient by __mica_div_dd), |u| <= 1/32, and
   atan u = u + u^3 A(u^2), A a minimax polynomial of degree 3 (error under 2^-62 relative). The
   table holds atan(j/16) as pairs. __mica_atan_big, for t = 1/a past 1, shares them. */
#include "__math.h"

static const double AT[17][2] = {
    {0.0, 0.0},
    {0x1.ff55bb72cfdeap-5, -0x1.c934d86d23f1dp-60},
    {0x1.fd5ba9aac2f6ep-4, -0x1.cd37686760c17p-59},
    {0x1.7b97b4bce5b02p-3, 0x1.347b0b4f881cap-58},
    {0x1.f5b75f92c80ddp-3, 0x1.8ab6e3cf7afbdp-57},
    {0x1.362773707ebccp-2, -0x1.963a544b672d8p-57},
    {0x1.6f61941e4def1p-2, -0x1.c63aae6f6e918p-56},
    {0x1.a64eec3cc23fdp-2, -0x1.24dec1b50b7ffp-56},
    {0x1.dac670561bb4fp-2, 0x1.a2b7f222f65e2p-56},
    {0x1.0657e94db30d0p-1, -0x1.d5b495f6349e6p-56},
    {0x1.1e00babdefeb4p-1, -0x1.928df287a668fp-58},
    {0x1.345f01cce37bbp-1, 0x1.1021137c71102p-55},
    {0x1.4978fa3269ee1p-1, 0x1.2419a87f2a458p-56},
    {0x1.5d58987169b18p-1, 0x1.0028e4bc5e7cap-57},
    {0x1.700a7c5784634p-1, -0x1.8c34d25aadef6p-56},
    {0x1.819d0b7158a4dp-1, -0x1.bf76229d3b917p-56},
    {0x1.921fb54442d18p-1, 0x1.1a62633145c07p-55}
};

static const double AA[4] = {
    -0x1.55555555554edp-2, 0x1.999999979f67cp-3, -0x1.249231493bfb4p-3,
    0x1.c6398579ef3c2p-4
};

struct __mica_dd __mica_atan_k(double th, double tl, int j)
{
    struct __mica_dd n, d, u, r;
    double c = j / 16.0, h, z;

    u.hi = th;
    u.lo = tl;
    if (j) {
        __MICA_FAST_TWO_SUM(n.hi, n.lo, th - c, tl);
        __MICA_HI21(h, th);
        __MICA_TWO_SUM(d.hi, d.lo, 1.0, c * h);
        d.lo += c * (th - h) + c * tl;
        u = __mica_div_dd(n, d);
    }
    z = u.hi * u.hi;
    __MICA_FAST_TWO_SUM(r.hi, r.lo, AT[j][0], u.hi + ((AT[j][1] + u.lo) + u.hi * z * __mica_poly(z, AA, 4)));
    return r;
}

/* 16/(j - 1/2) for j from 1 to 16: 1/a is within 1/32 of j/16 for a between entries j and j - 1. */
static const double ATH[16] = {
    0x1.0000000000000p+5, 0x1.5555555555555p+3, 0x1.999999999999ap+2, 0x1.2492492492492p+2,
    0x1.c71c71c71c71cp+1, 0x1.745d1745d1746p+1, 0x1.3b13b13b13b14p+1, 0x1.1111111111111p+1,
    0x1.e1e1e1e1e1e1ep+0, 0x1.af286bca1af28p+0, 0x1.8618618618618p+0, 0x1.642c8590b2164p+0,
    0x1.47ae147ae147bp+0, 0x1.2f684bda12f68p+0, 0x1.1a7b9611a7b96p+0, 0x1.0842108421084p+0
};

#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54

/* atan(a) for a > 1 as a pair: π/2 - atan c - atan u, with 1/a within 1/32 of c = j/16 and
   u = (1 - c a)/(a + c) formed as a pair without forming 1/a (1 - c a exact by splitting a). */
struct __mica_dd __mica_atan_big(double a)
{
    struct __mica_dd n, d, u, r;
    double c, h, z, s, e;
    int j;

    for (j = 16; j > 0 && a >= ATH[j - 1]; j--)
        ;
    c = j / 16.0;
    __MICA_HI21(h, a);
    __MICA_FAST_TWO_SUM(n.hi, n.lo, 1.0 - c * h, -(c * (a - h)));
    __MICA_TWO_SUM(d.hi, d.lo, a, c);
    u = __mica_div_dd(n, d);
    z = u.hi * u.hi;
    __MICA_TWO_SUM(s, e, PIO2_HI, -AT[j][0]);
    __MICA_FAST_TWO_SUM(r.hi, r.lo, s,
                      e + ((((PIO2_LO - AT[j][1]) - u.hi) - u.lo) - u.hi * z * __mica_poly(z, AA, 4)));
    return r;
}
