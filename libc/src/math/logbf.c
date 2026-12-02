/* logbf: the unbiased exponent of the float x as a float, subnormals by their own, on its own bits
   (C99 §7.12.6.11, F.9.3.11); a zero gives -HUGE_VALF with ERANGE, an infinity +HUGE_VALF, and a NaN a
   NaN. */
#include <math.h>
#include <errno.h>
#include "__math.h"

float logbf(float x)
{
    union __mica_fbits v;
    int e;

    v.f = x;
    if (x != x)
        return x + x;
    if (!(v.u << 1)) {
        errno = ERANGE;
        return -HUGE_VALF;
    }
    if (__MICA_FFIELD(v) == 255)
        return HUGE_VALF;
    __mica_unpackf(x, &e);
    return (float)(e + 23);
}
