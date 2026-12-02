/* __mica_erff_k: erf(a) - a = a R(a^2) for |a| < 0.5, R a minimax polynomial of degree 5 with R(0) =
   2/sqrt(π) - 1, fitted for this library by the Remez algorithm to 2^-30.1 of erf a. */
#include "__math.h"

float __mica_erff_k(float a)
{
    float z = a * a;

    return a * (0x1.06eba8p-3f + z * (-0x1.812746p-2f + z * (0x1.ce2ef2p-4f + z * (-0x1.b82018p-6f +
        z * (0x1.54ceb2p-8f + z * -0x1.9353bcp-11f)))));
}
