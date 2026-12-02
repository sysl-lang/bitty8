/* __mica_div_dd: n / d as a pair (docs/libc.md § Transcendental functions). The quotient's double
   q = n.hi / d.hi is corrected once by the remainder n - q · d, found exactly for q · d.hi
   (__mica_mul_dd) and to first order for the low parts; d is normalized first, which the correction
   needs, since an error of d.lo / d.hi would otherwise come back squared. */
#include "__math.h"

struct __mica_dd __mica_div_dd(struct __mica_dd n, struct __mica_dd d)
{
    struct __mica_dd r, p;
    double dh, dl, q, rem;

    __MICA_FAST_TWO_SUM(dh, dl, d.hi, d.lo);
    q = n.hi / dh;
    p = __mica_mul_dd(q, dh);
    rem = (((n.hi - p.hi) - p.lo) + n.lo) - q * dl;
    __MICA_FAST_TWO_SUM(r.hi, r.lo, q, rem / dh);
    return r;
}
