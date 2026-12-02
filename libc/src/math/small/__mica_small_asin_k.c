/* __mica_small_asin_k: asin(s) - s = s^3 A(s^2) for |s| <= 1/2, z = s^2, A a minimax polynomial of
   degree 12 fitted for this library, relative error 2^-59.7 of the arcsine (docs/libc.md § The small
   math tier). */
#include "__math.h"

static const double A[13] = {
    0x1.5555555555562p-3, 0x1.33333333302afp-4, 0x1.6db6db70ccf93p-5, 0x1.f1c71afd2dbd5p-6,
    0x1.6e8bd4c62de7cp-6, 0x1.1c4a93819d318p-6, 0x1.ca119b2625e94p-7, 0x1.75eee760e9675p-7,
    0x1.5f163b2b98f22p-7, 0x1.0239922437bdap-8, 0x1.5ada231bbaeb4p-6, -0x1.4c38cec8bc137p-6,
    0x1.07c477a448475p-5
};

double __mica_small_asin_k(double s, double z)
{
    return s * z * __mica_poly(z, A, 13);
}
