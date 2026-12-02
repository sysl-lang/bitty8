/* __mica_small_cos_k: cos(r + rl) = 1 - r^2/2 + (r^4 C(r^2) - r rl) for |r| <= π/4 and rl below an ulp
   of r, C a minimax polynomial of degree 5 fitted for this library, relative error 2^-63.3 of the
   cosine. w = 1 - r^2/2 is rounded and what the rounding took, (1 - w) - r^2/2, exact, is added back
   with the small part (docs/libc.md § The small math tier). */
#include "__math.h"

static const double C[6] = {
    0x1.5555555555553p-5, -0x1.6c16c16c15eb2p-10, 0x1.a01a019dcd397p-16, -0x1.27e4f8be3da43p-22,
    0x1.1eea59c882c5dp-29, -0x1.8fe25376d93e0p-37
};

double __mica_small_cos_k(double r, double rl)
{
    double z = r * r, h = 0.5 * z, w = 1 - h;

    return w + (((1 - w) - h) + (z * z * __mica_poly(z, C, 6) - r * rl));
}
