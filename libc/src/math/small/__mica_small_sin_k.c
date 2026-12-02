/* __mica_small_sin_k: sin(r + rl) = r + (rl + r^3 S(r^2)) for |r| <= π/4 and rl below an ulp of r, S a
   minimax polynomial of degree 5 fitted for this library, relative error 2^-57.7 of the sine
   (docs/libc.md § The small math tier). */
#include "__math.h"

static const double S[6] = {
    -0x1.555555555554dp-3, 0x1.111111110fd03p-7, -0x1.a01a019c823b5p-13, 0x1.71de35c7f2c19p-19,
    -0x1.ae5e9bc74c475p-26, 0x1.5da095e638e09p-33
};

double __mica_small_sin_k(double r, double rl)
{
    double z = r * r;

    return r + (rl + r * z * __mica_poly(z, S, 6));
}
