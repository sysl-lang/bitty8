/* acosh (C99 §7.12.5.1, F.9.2.1): log(x + sqrt(x^2 - 1)) by __b8_log_root; past 2^28, log x + log 2 as
   pairs. acosh 1 is +0 and acosh +∞ +∞; x < 1 is a NaN with EDOM (docs/libc.md § Transcendental
   functions). */
#include <math.h>
#include <errno.h>
#include "__math.h"

#define LN2_HI 0x1.62e42fefa39efp-1
#define LN2_LO 0x1.abc9e3b39803fp-56

double acosh(double x)
{
    union __b8_dbits v;
    struct __b8_dd l;
    double s, e;

    if (x != x || x == HUGE_VAL)
        return x;
    if (x < 1) {
        errno = EDOM;
        v.u = __B8_DNAN;
        return v.d;
    }
    if (x == 1)
        return 0;
    if (x > 0x1p28) {
        l = __b8_log_dd(x, 0);
        __B8_TWO_SUM(s, e, l.hi, LN2_HI);
        return s + (e + (l.lo + LN2_LO));
    }
    return __b8_log_root(x, -1).hi;
}
