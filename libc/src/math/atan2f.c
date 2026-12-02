/* atan2f: the angle of (x, y) in [-π, π] (C99 §7.12.4.4, F.9.1.4): θ = atan(|y|/|x|) by __mica_atanf_k,
   which takes the two magnitudes, both scaled by a power of two first so that neither under- nor
   overflows, and π - θ for x < 0 with π as a pair, rounding once. Annex F's cases: atan2(±0, -0 or
   x < 0) is ±π, atan2(±0, +0 or x > 0) ±0, a zero x gives ±π/2, atan2(±y, -∞) ±π and (±y, +∞) ±0 for
   a finite y, atan2(±∞, x) ±π/2 for a finite x, and (±∞, -∞) ±3π/4, (±∞, +∞) ±π/4; no domain error is
   raised for two zeros. A quotient below 2^-26 with x > 0 is the result itself (docs/libc.md § The
   float forms). */
#include <math.h>
#include "__math.h"

#define PI_HI 0x1.921fb6p+1f
#define PI_LO -0x1.777a5cp-24f
#define PIO2 0x1.921fb6p+0f
#define PIO4 0x1.921fb6p-1f
#define PI3O4 0x1.2d97c8p+1f

float atan2f(float y, float x)
{
    union __mica_fbits v;
    struct __mica_ff a;
    float ax, ay, s, e, r;
    int sy;

    if (x != x || y != y)
        return x + y;
    v.f = y;
    sy = v.b[3] & 0x80;
    if (y == 0.0f) {
        v.f = x;
        r = v.b[3] & 0x80 ? PI_HI : 0.0f;
        return sy ? -r : r;
    }
    if (x == 0.0f)
        return sy ? -PIO2 : PIO2;
    ax = x < 0.0f ? -x : x;
    ay = y < 0.0f ? -y : y;
    if (ax == HUGE_VALF) {
        if (ay == HUGE_VALF)
            r = x < 0.0f ? PI3O4 : PIO4;
        else
            r = x < 0.0f ? PI_HI : 0.0f;
        return sy ? -r : r;
    }
    if (ay == HUGE_VALF)
        return sy ? -PIO2 : PIO2;
    if (x > 0.0f && ay < ax * 0x1p-26f) {
        r = __mica_tinyf(ay / ax);
        return sy ? -r : r;
    }
    s = ax > ay ? ax : ay;
    if (s > 0x1p60f) {
        ax *= 0x1p-64f;
        ay *= 0x1p-64f;
    } else if (s < 0x1p-60f) {
        ax *= 0x1p64f;
        ay *= 0x1p64f;
    }
    a = __mica_atanf_k(ay, ax);
    if (x < 0.0f) {
        __MICA_FTWO_SUM(s, e, PI_HI, -a.hi);
        r = s + (e + (PI_LO - a.lo));
    } else {
        r = a.hi + a.lo;
    }
    return sy ? -r : r;
}
