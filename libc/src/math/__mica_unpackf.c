/* __mica_unpackf: the magnitude of a finite nonzero float as m · 2^e, m with bit 23 set: subnormals are
   normalized. The float twin of __mica_unpack. */
#include "__math.h"

unsigned long __mica_unpackf(float x, int *e)
{
    union __mica_fbits v;
    unsigned long m;
    int field;

    v.f = x;
    m = v.u & 0x7FFFFF;
    field = __MICA_FFIELD(v);
    if (field) {
        *e = field - 150;
        return m | 0x800000;
    }
    *e = -149;
    while (!(m & 0x800000)) {
        m <<= 1;
        --*e;
    }
    return m;
}
