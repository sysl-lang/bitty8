/* frexpf: the float x as a fraction in [0.5, 1) times 2^*e, subnormals included, on its own bits; a
   zero, an infinity or a NaN is x itself with *e 0 (C99 §7.12.6.4, F.9.3.4). */
#include <math.h>
#include "__math.h"

float frexpf(float x, int *e)
{
    union __mica_fbits v;
    unsigned long m;
    int k;

    v.f = x;
    *e = 0;
    if (!(v.u << 1) || __MICA_FFIELD(v) == 255)
        return x;
    m = __mica_unpackf(x, &k);
    *e = k + 24;
    v.u = (v.u & __MICA_FSIGN) | 0x3F000000 | (m & 0x7FFFFF);
    return v.f;
}
