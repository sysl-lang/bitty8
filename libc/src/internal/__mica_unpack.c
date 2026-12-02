/* __mica_unpack: the magnitude of a finite nonzero double as m · 2^e, m with bit 52 set, a subnormal
   normalized (docs/libc.md § Floating point). A member of its own, so printf's formatter, which needs
   only this, does not link __mica_pack. */
#include "__fp.h"

unsigned long long __mica_unpack(unsigned long long u, int *e)
{
    int field = __MICA_DFIELD(u);
    unsigned long long m = u & __MICA_DFRAC;

    if (field) {
        *e = field - 1075;
        return m | __MICA_DHIDDEN;
    }
    *e = -1074;
    while (!(m & __MICA_DHIDDEN)) {
        m += m;
        --*e;
    }
    return m;
}
