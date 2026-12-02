/* __mica_small_sinpi: |sin(π x)| for x not an integer, |x| < 2^52 — the reflection formula's sine. x is
   reduced exactly to f = x - 2 n in [-1, 1], then to a = |f| or 1 - |f| in [0, 1/2], and sin(π a) or
   cos(π (1/2 - a)) by the small tier's kernels, π a carried as a pair: π = P_A + P_R with P_A its top 21
   bits, a = a_h + a_l with a_h its top 21, so P_A a_h and P_A a_l are exact and only P_R a, some 2^-20
   of the product, is rounded (docs/libc.md § The small math tier). */
#include "__math.h"

#define P_A 0x1.921fb00000000p+1
#define P_R 0x1.5110b4611a626p-21

double __mica_small_sinpi(double x)
{
    double h = x * 0.5, c = h < 0 ? -0x1p52 : 0x1p52, a, l, r;
    int s;

    a = x - 2 * ((h + c) - c);
    if (a < 0)
        a = -a;
    if (a > 0.5)
        a = 1 - a;
    s = a <= 0.25;
    if (!s)
        a = 0.5 - a;
    __MICA_HI21(h, a);
    l = P_A * (a - h) + P_R * a;
    h *= P_A;
    r = h + l;
    l -= r - h;
    if (s)
        return __mica_small_sin_k(r, l);
    return __mica_small_cos_k(r, l);
}
