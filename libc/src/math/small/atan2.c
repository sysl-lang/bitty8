/* atan2, small tier (C99 §7.12.4.4, F.9.1.4): θ = atan(|y|/|x|) by __mica_small_atan, which never rounds
   the quotient alone (both scaled down first when either is past 2^1000, up when both are below
   2^-900), and π - θ for a negative x,
   π's low part added with θ. The special cases are Annex F's, as the exact tier's: a zero y is
   ±0 or ±π by the sign of x, a zero x ±π/2, the infinities' angles their limits; atan2 of two zeros
   is no error; a tiny result is ERANGE (docs/libc.md § The small math tier). */
#include <math.h>
#include "__math.h"

#define PI_HI 0x1.921fb54442d18p+1
#define PI_LO 0x1.1a62633145c07p-53
#define PIO2_HI 0x1.921fb54442d18p+0
#define PIO2_LO 0x1.1a62633145c07p-54
#define PIO4 0x1.921fb54442d18p-1
#define PI3O4 0x1.2d97c7f3321d2p+1

double atan2(double y, double x)
{
    union __mica_dbits v;
    double ax, ay, r;
    int sy;

    if (x != x || y != y)
        return x + y;
    v.d = y;
    sy = v.b[7] & 0x80;
    if (y == 0) {
        v.d = x;
        r = v.b[7] & 0x80 ? PI_HI : 0;
        return sy ? -r : r;
    }
    if (x == 0)
        return sy ? -PIO2_HI : PIO2_HI;
    ax = x < 0 ? -x : x;
    ay = y < 0 ? -y : y;
    if (ax == HUGE_VAL) {
        if (ay == HUGE_VAL)
            r = x < 0 ? PI3O4 : PIO4;
        else
            r = x < 0 ? PI_HI : 0;
        return sy ? -r : r;
    }
    if (ay == HUGE_VAL)
        return sy ? -PIO2_HI : PIO2_HI;
    if (ay <= ax) {
        if (x > 0 && ay < ax * 0x1p-28) {
            r = __mica_tiny(ay / ax);
            return sy ? -r : r;
        }
        if (x < 0 && ay < ax * 0x1p-60)
            return sy ? -PI_HI : PI_HI;
    } else if (ax < ay * 0x1p-60) {
        return sy ? -PIO2_HI : PIO2_HI;
    }
    if (ax > 0x1p1000 || ay > 0x1p1000) {
        ax *= 0x1p-4;
        ay *= 0x1p-4;
    } else if (ax < 0x1p-900 && ay < 0x1p-900) {
        ax *= 0x1p600;
        ay *= 0x1p600;
    }
    r = __mica_small_atan(ay, ax);
    if (x < 0)
        r = PI_HI - (r - PI_LO);
    return sy ? -r : r;
}
