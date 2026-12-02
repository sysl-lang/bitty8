/* __mica_expk: exp(hi + lo) as y · 2^n, y a pair in [0.98, 2.03], for |hi| at most 746 (docs/libc.md
   § Transcendental functions). Tang's table method (ACM TOMS 15(2), 1989) with 32 entries: k is hi ·
   32/log 2 rounded, and r = hi + lo - k · log 2/32 is found Cody–Waite style, log 2/32 split into L1,
   a multiple of 2^-42 whose product with any |k| below 2^16 is exact, and L2, the rest. Then
   e^(hi + lo) = 2^(k div 32) · 2^((k mod 32)/32) · e^r, the power from the table T as a pair, and
   e^r - 1 = r + r^2 Q(r) on |r| <= 0.0112, Q a minimax polynomial of degree 4 fitted by the Remez
   algorithm (error under 2^-62.9). The rounding error of r's sum is carried as c, e^c being 1 + c. */
#include "__math.h"

#define INV_L 0x1.71547652b82fep+5
#define L1 0x1.62e42fefa0000p-6
#define L2 0x1.cf79abc9e3b3ap-45

static const double QE[5] = {
    0x1.0000000000000p-1, 0x1.55555555472eep-3, 0x1.5555555552486p-5,
    0x1.111160ab114f1p-7, 0x1.6c16fa56084ebp-10
};

/* 2^(j/32) as the double nearest it and the double nearest the rest. */
static const double T[32][2] = {
    {0x1.0000000000000p+0, 0.0},
    {0x1.059b0d3158574p+0, 0x1.d73e2a475b465p-55},
    {0x1.0b5586cf9890fp+0, 0x1.8a62e4adc610bp-54},
    {0x1.11301d0125b51p+0, -0x1.6c51039449b3ap-54},
    {0x1.172b83c7d517bp+0, -0x1.19041b9d78a76p-55},
    {0x1.1d4873168b9aap+0, 0x1.e016e00a2643cp-54},
    {0x1.2387a6e756238p+0, 0x1.9b07eb6c70573p-54},
    {0x1.29e9df51fdee1p+0, 0x1.612e8afad1255p-55},
    {0x1.306fe0a31b715p+0, 0x1.6f46ad23182e4p-55},
    {0x1.371a7373aa9cbp+0, -0x1.63aeabf42eae2p-54},
    {0x1.3dea64c123422p+0, 0x1.ada0911f09ebcp-55},
    {0x1.44e086061892dp+0, 0x1.89b7a04ef80d0p-59},
    {0x1.4bfdad5362a27p+0, 0x1.d4397afec42e2p-56},
    {0x1.5342b569d4f82p+0, -0x1.07abe1db13cadp-55},
    {0x1.5ab07dd485429p+0, 0x1.6324c054647adp-54},
    {0x1.6247eb03a5585p+0, -0x1.383c17e40b497p-54},
    {0x1.6a09e667f3bcdp+0, -0x1.bdd3413b26456p-54},
    {0x1.71f75e8ec5f74p+0, -0x1.16e4786887a99p-55},
    {0x1.7a11473eb0187p+0, -0x1.41577ee04992fp-55},
    {0x1.82589994cce13p+0, -0x1.d4c1dd41532d8p-54},
    {0x1.8ace5422aa0dbp+0, 0x1.6e9f156864b27p-54},
    {0x1.93737b0cdc5e5p+0, -0x1.75fc781b57ebcp-57},
    {0x1.9c49182a3f090p+0, 0x1.c7c46b071f2bep-56},
    {0x1.a5503b23e255dp+0, -0x1.d2f6edb8d41e1p-54},
    {0x1.ae89f995ad3adp+0, 0x1.7a1cd345dcc81p-54},
    {0x1.b7f76f2fb5e47p+0, -0x1.5584f7e54ac3bp-56},
    {0x1.c199bdd85529cp+0, 0x1.11065895048ddp-55},
    {0x1.cb720dcef9069p+0, 0x1.503cbd1e949dbp-56},
    {0x1.d5818dcfba487p+0, 0x1.2ed02d75b3707p-55},
    {0x1.dfc97337b9b5fp+0, -0x1.1a5cd4f184b5cp-54},
    {0x1.ea4afa2a490dap+0, -0x1.e9c23179c2893p-54},
    {0x1.f50765b6e4540p+0, 0x1.9d3e12dd8a18bp-54}
};

struct __mica_dd __mica_expk(double hi, double lo, int *n)
{
    struct __mica_dd y;
    double t = hi * INV_L, kd, r, c, qlo, th, ylo;
    long k = (long)(t >= 0 ? t + 0.5 : t - 0.5);
    int j = (int)(k & 31);

    kd = (double)k;
    __MICA_FAST_TWO_SUM(r, c, hi - kd * L1, lo - kd * L2);
    qlo = r * r * __mica_poly(r, QE, 5) + c;
    th = T[j][0];
    ylo = th * r + (th * qlo + T[j][1]);
    __MICA_FAST_TWO_SUM(y.hi, y.lo, th, ylo);
    *n = (int)((k - j) / 32);
    return y;
}
