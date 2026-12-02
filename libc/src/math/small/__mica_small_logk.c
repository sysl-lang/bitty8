/* __mica_small_logk: log z = f - P for x = z · 2^m, z in [√½, √2): f = z - 1, exact, is answered in *fp
   and P returned. With s = f/(2 + f), log(1 + f) = 2 atanh s = 2s + s^3 W(s^2), |s| <= 0.1716, W a
   minimax polynomial of degree 6 fitted for this library (relative error 2^-59.3 of the logarithm);
   since 2s = f - s f, the sum is f - P with P = s (f - s^2 W), some f/2 smaller than f, which the
   caller subtracts last with its own small terms, so the result is rounded once and keeps its relative
   precision (docs/libc.md § The small math tier). */
#include "__math.h"

static const double W[7] = {
    0x1.555555555557cp-1, 0x1.9999999985606p-2, 0x1.2492493dfe557p-2, 0x1.c71c54c19fd22p-3,
    0x1.7465c2336f3e6p-3, 0x1.39acec7217670p-3, 0x1.2e9f7eec52459p-3
};

double __mica_small_logk(double x, int *m, double *fp)
{
    union __mica_dbits v;
    double f, s, z;
    int e = 0;

    v.d = x;
    if (!(v.b[7] & 0x7F) && !(v.b[6] & 0xF0)) {
        v.d = x * 0x1p54;
        e = -54;
    }
    e += (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) - 1023;
    /* z in [1, 2), then halved when above √2 */
    v.b[7] = 0x3F;
    v.b[6] = (unsigned char)(v.b[6] | 0xF0);
    if (v.d > 0x1.6a09e667f3bcdp+0) {
        v.b[6] &= 0xEF;
        e++;
    }
    *m = e;
    f = v.d - 1;
    *fp = f;
    s = f / (2 + f);
    z = s * s;
    return s * (f - z * __mica_poly(z, W, 7));
}
