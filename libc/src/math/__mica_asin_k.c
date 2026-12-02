/* __mica_asin_k: asin(s) - s = s^3 P(s^2) for s^2 = z <= 1/4, P a minimax polynomial of degree 12
   (error under 2^-59 relative to s), shared by asin and acos (docs/libc.md § Transcendental
   functions). */
#include "__math.h"

static const double ASP[13] = {
    0x1.5555555555578p-3, 0x1.333333332df1ep-4, 0x1.6db6db722ad31p-5,
    0x1.f1c71a8bdeb88p-6, 0x1.6e8bdfde7237ap-6, 0x1.1c49de9fab639p-6,
    0x1.ca21349e5a823p-7, 0x1.757813325c749p-7, 0x1.6187af99c4615p-7,
    0x1.e18aa7a403afbp-9, 0x1.64f334232ba07p-6, -0x1.59e1112190e8fp-6,
    0x1.0bdd8c6339248p-5
};

double __mica_asin_k(double s, double z)
{
    return s * z * __mica_poly(z, ASP, 13);
}
