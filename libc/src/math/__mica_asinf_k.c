/* __mica_asinf_k: asin(s) - s = s z P(z) for s^2 = z <= 1/4, P a minimax polynomial of degree 5 fitted for
   this library by the Remez algorithm to 2^-29.4 of asin s. */
#include "__math.h"

float __mica_asinf_k(float s, float z)
{
    return s * z * (0x1.555556p-3f + z * (0x1.3330a8p-4f + z * (0x1.6e0faap-5f + z * (0x1.f0ad68p-6f +
        z * (0x1.4b126ap-6f + z * 0x1.e19c78p-6f)))));
}
