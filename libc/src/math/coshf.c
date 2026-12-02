/* coshf (C99 §7.12.5.4, F.9.2.4): (e^|x| + e^-|x|)/2 by __mica_ehalff, overflowing (ERANGE) past
   89.4159851. cosh of a tiny x is 1, cosh ±∞ +∞ (docs/libc.md § The float forms). */
#include <math.h>
#include <errno.h>
#include "__math.h"

float coshf(float x)
{
    float a = x < 0.0f ? -x : x;

    if (x != x || a == HUGE_VALF)
        return a + a;
    if (a < 0x1p-12f)
        return 1.0f;
    if (a > 89.5f) {
        errno = ERANGE;
        return HUGE_VALF;
    }
    return __mica_ehalff(a, 1.0f);
}
