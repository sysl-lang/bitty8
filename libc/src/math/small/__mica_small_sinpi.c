/* __mica_small_sinpi: |sin(π x)| for x not an integer, |x| < 2^52 — the reflection formula's sine. x is
   reduced exactly to f = x - 2 n in [-1, 1], then to a = |f| or 1 - |f| in [0, 1/2], and sin(π a) or
   cos(π (1/2 - a)) by the small tier's kernels, π a carried with π's low part (docs/libc.md § The small
   math tier). */
#include "__math.h"

#define PI_HI 0x1.921fb54442d18p+1
#define PI_LO 0x1.1a62633145c07p-53

double __mica_small_sinpi(double x)
{
    double h = x * 0.5, c = h < 0 ? -0x1p52 : 0x1p52, a;

    a = x - 2 * ((h + c) - c);
    if (a < 0)
        a = -a;
    if (a > 0.5)
        a = 1 - a;
    if (a <= 0.25)
        return __mica_small_sin_k(PI_HI * a, PI_LO * a);
    a = 0.5 - a;
    return __mica_small_cos_k(PI_HI * a, PI_LO * a);
}
