/* atan2: the angle of (x, y) in [-π, π] (C99 §7.12.4.4, F.9.1.4). The smaller of |x|, |y| over the
   larger is formed as a pair (both scaled by a power of two first, so neither under- nor overflows),
   its arctangent taken by __mica_atan_k, and the quadrant applied with π and π/2 as pairs, rounding once.
   Annex F's cases: atan2(±0, -0 or x < 0) is ±π, atan2(±0, +0 or x > 0) ±0, a zero x gives ±π/2,
   atan2(±y, -∞) ±π and (±y, +∞) ±0 for a finite y, atan2(±∞, x) ±π/2 for a finite x, and (±∞, -∞)
   ±3π/4, (±∞, +∞) ±π/4; no domain error is raised for two zeros. A quotient below 2^-28 with x > 0 is
   the result itself (docs/libc.md § Transcendental functions). */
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
    struct __mica_dd n, d, q, a;
    double ax, ay, s, e, r;
    int sy, f;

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
    if ((ax > ay ? ax : ay) < 0x1p-900) {
        ax *= 0x1p600;
        ay *= 0x1p600;
    }
    v.d = ax > ay ? ax : ay;
    f = 1023 - (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4));
    n.hi = __mica_scale2(ay <= ax ? ay : ax, f);
    d.hi = __mica_scale2(ay <= ax ? ax : ay, f);
    n.lo = 0;
    d.lo = 0;
    q = __mica_div_dd(n, d);
    a = __mica_atan_k(q.hi, q.lo, (int)(q.hi * 16 + 0.5));
    if (ay <= ax) {
        if (x < 0) {
            __MICA_TWO_SUM(s, e, PI_HI, -a.hi);
            r = s + (e + (PI_LO - a.lo));
        } else {
            r = a.hi;
        }
    } else if (x < 0) {
        __MICA_TWO_SUM(s, e, PIO2_HI, a.hi);
        r = s + (e + (PIO2_LO + a.lo));
    } else {
        __MICA_TWO_SUM(s, e, PIO2_HI, -a.hi);
        r = s + (e + (PIO2_LO - a.lo));
    }
    return sy ? -r : r;
}
