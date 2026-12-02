/* __mica_small_erfc_k: erfc x = (result) · 2^n for 0.75 <= x < 27.3, as e^-x^2 g(x): x^2 is an exact pair
   (x split into 21 bits and the rest) and e^-x^2 = (1 + e) 2^n by __mica_small_expk, and g = t Q(t -
   0.4) with t = 1/(1 + x/2) and Q a minimax polynomial of degree 21 fitted for this library over the
   whole range, relative error 2^-54.2. g moves with t some 1.6 times as fast, so the error of the
   rounded t, tl, is found — its product with 1 + x/2, split, exact — and taken in at first order:
   g(t + tl) = g + tl (Q + t Q'), Q' from Q's first terms (docs/libc.md § The small math tier). */
#include "__math.h"

static const double Q[22] = {
    0x1.ca3e31c6b4478p-2, 0x1.292708b0654f8p-1, 0x1.031a46abbcaf6p-1, 0x1.9eb400e411070p-3,
    -0x1.b9ca62fbcdf14p-4, -0x1.2db0a810a3d22p-3, 0x1.47e45aee03496p-5, 0x1.bd724d60c6088p-4,
    -0x1.4f4a288826d17p-5, -0x1.672c720a44344p-4, 0x1.0c9d1b4ac4691p-4, 0x1.ffedb9ca4c37bp-5,
    -0x1.9f333d29fb6fbp-4, -0x1.88f2bdb6825c9p-7, 0x1.072de2c55c647p-3, -0x1.4502c34224714p-4,
    -0x1.bacc8707545a7p-4, 0x1.96c2e0bc31825p-3, 0x1.9e8a695216575p-7, -0x1.18cb86cbc1f39p-2,
    0x1.282e12925ab2cp-4, 0x1.9572c2c0cb24cp-3
};

double __mica_small_erfc_k(double x, int *n)
{
    double h, l, s, d, dl, dh, t, th, q, g, e;

    __MICA_HI21(h, x);
    l = -(x - h) * (x + h);
    h = -h * h;
    s = h + l;
    e = __mica_small_expk(s, (h - s) + l, n);
    /* t + tl = 1/(d + dl), d + dl = 1 + x/2 exactly */
    __MICA_TWO_SUM(d, dl, 1.0, 0.5 * x);
    t = 1 / d;
    __MICA_HI21(th, t);
    __MICA_HI21(dh, d);
    l = t * ((((1 - th * dh) - th * (d - dh)) - (t - th) * dh) - ((t - th) * (d - dh) + t * dl));
    s = t - 0.4;
    q = __mica_poly(s, Q, 22);
    g = t * q + l * (q + t * (Q[1] + s * (2 * Q[2] + s * (3 * Q[3] + s * (4 * Q[4])))));
    return g + e * g;
}
