/* __mica_poly: c[0] + x (c[1] + x (... + x c[k-1])), Horner's rule, k at least 1 — every kernel
   polynomial of the transcendental functions (docs/libc.md § Transcendental functions). */
#include "__math.h"

double __mica_poly(double x, const double *c, int k)
{
    double r = c[k - 1];

    while (--k > 0)
        r = c[k - 1] + x * r;
    return r;
}
