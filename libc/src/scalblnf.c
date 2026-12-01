/* scalblnf: x · 2^n rounded once into binary32 by __b8_pack, with scalbln's range errors (C99
   §7.12.6.13). */
#include <math.h>
#include "__fp.h"

float scalblnf(float x, long n)
{
    union __b8_dbits v;
    union __b8_fbits r;
    unsigned long long m;
    int e;

    v.d = x;
    if (!(v.u << 1) || __B8_DFIELD(v.u) == 0x7FF)
        return x;
    m = __b8_unpack(v.u, &e);
    if (n > 3000)
        n = 3000;
    if (n < -3000)
        n = -3000;
    r.u = (unsigned long)__b8_pack(m, e + (int)n, v.b[7] >> 7, 1);
    return r.f;
}
