/* modf: x's integral part in *ip and its fractional part as the result, both with x's sign and both
   exact; an infinity is its own integral part with a zero fraction, a NaN both (C99 §7.12.6.12,
   F.9.3.12). */
#include <math.h>

double modf(double x, double *ip)
{
    double t;

    if (x != x) {
        *ip = x;
        return x;
    }
    t = trunc(x);
    *ip = t;
    return copysign(x == t ? 0.0 : x - t, x);
}
