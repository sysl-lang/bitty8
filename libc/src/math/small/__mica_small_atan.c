/* __mica_small_atan: atan(n/d) in [0, π/2] for n >= 0 and d > 0 below 2^1022, without the quotient n/d
   ever rounded alone. Up to tan(π/8) it is atan t with t = n/d; to tan(3π/8), π/4 + atan t with t =
   (n - d)/(n + d); beyond, π/2 + atan t with t = -d/n; so |t| <= tan(π/8) and atan t = t + t^3 T(t^2), T
   a minimax polynomial of degree 10 fitted for this library, relative error 2^-59.3 of the arctangent.
   The constant is added last, its low part with the small terms (docs/libc.md § The small math
   tier). */
#include "__math.h"

#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54
#define PIO4_HI 0x1.921fb54442d18p-1
#define PIO4_LO 0x1.1a62633145c07p-55

static const double T[11] = {
    -0x1.555555555554ap-2, 0x1.9999999996e3fp-3, -0x1.249249231c2e7p-3, 0x1.c71c710aa1a42p-4,
    -0x1.745cfc705a3b7p-4, 0x1.3b1151bab19b0p-4, -0x1.10edfddb19159p-4, 0x1.df2d8787eea1ep-5,
    -0x1.9d5085f67bf46p-5, 0x1.38fefcc999b7fp-5, -0x1.27cc259978012p-6
};

double __mica_small_atan(double n, double d)
{
    double t, z, hi = 0, lo = 0;

    if (n > 0x1.3504f333f9de6p+1 * d) {
        t = -d / n;
        hi = PIO2_HI;
        lo = PIO2_LO;
    } else if (n > 0x1.a827999fcef32p-2 * d) {
        t = (n - d) / (n + d);
        hi = PIO4_HI;
        lo = PIO4_LO;
    } else {
        t = n / d;
    }
    z = t * t;
    return hi + (t + (t * z * __mica_poly(z, T, 11) + lo));
}
