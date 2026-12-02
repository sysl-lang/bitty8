/* __mica_small_scaled: y · 2^n rounded once into binary64. A normal result is y with n added to its
   exponent; past DBL_MAX it is an infinity with ERANGE; below DBL_MIN, y · 2^(n + 64), still normal and
   exact, times 2^-64 — the one multiplication rounds it once into the subnormals — with ERANGE when
   the result is subnormal or zero and inexact: always when `inexact`, else when the scaling lost bits
   (docs/libc.md § Range errors). */
#include <math.h>
#include <errno.h>
#include "__math.h"

double __mica_small_scaled(double y, int n, int inexact)
{
    union __mica_dbits v;
    double w;
    int field;

    v.d = y;
    field = (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) + n;
    if (y == 0 || (field > 0 && field < 2047))
        return __mica_scale2(y, n);
    if (field > 0) {
        errno = ERANGE;
        return y < 0 ? -HUGE_VAL : HUGE_VAL;
    }
    if (field > -64) {
        w = __mica_scale2(y, n + 64);
        v.d = w * 0x1p-64;
        inexact |= v.d * 0x1p64 != w;
    } else {
        v.d = y * 0;
        inexact = 1;
    }
    if (inexact && !(v.b[7] & 0x7F) && !(v.b[6] & 0xF0))
        errno = ERANGE;
    return v.d;
}
