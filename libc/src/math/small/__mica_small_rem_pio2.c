/* __mica_small_rem_pio2: x = q · π/2 + r for |x| < 2^20 · π/2 (about 1.65 · 10^6), q x · 2/π rounded to
   an integer and r = x - q · π/2 by Cody and Waite's reduction, π/2 in four parts, the first three of
   33 bits or fewer, so q, at most 2^20, times each of them and x less the first are exact. Each
   difference is either exact (its operands within a factor of two) or far larger than what is still
   to come off, and the rounding error of the two that matter is kept as Dekker's fast two-sum finds
   it, so r keeps its relative precision however near x lies to a multiple of π/2 — the four parts
   carry π/2 to 2^-150. A larger finite x goes to __mica_small_rem_big (docs/libc.md § The small math
   tier). q mod 4 is answered, and r as r[0] + r[1], r[0] rounded and r[1] the rest. */
#include "__math.h"

#define BOUND 0x1.921fb54442d18p+20
#define INV_PIO2 0x1.45f306dc9c883p-1
#define PIO2_1 0x1.921fb54400000p+0
#define PIO2_2 0x1.0b4611a600000p-34
#define PIO2_3 0x1.3198a2e000000p-69
#define PIO2_4 0x1.b839a252049c1p-104
/* x rounded to the nearest integer, ties to even, for |x| < 2^52: 2^52 + |x| has no fraction bits. */
static double nearest(double x)
{
    double c = x < 0 ? -0x1p52 : 0x1p52;

    return (x + c) - c;
}

int __mica_small_rem_pio2(double x, double *r)
{
    double q, s, e, t, w;

    if (x >= BOUND || x <= -BOUND)
        return __mica_small_rem_big(x, r);
    q = nearest(x * INV_PIO2);
    t = x - q * PIO2_1;
    w = q * PIO2_2;
    s = t - w;
    e = (t - s) - w;
    w = q * PIO2_3;
    t = s - w;
    e += (s - t) - w;
    e -= q * PIO2_4;
    r[0] = t + e;
    r[1] = e - (r[0] - t);
    return (int)(q - 4 * nearest(q * 0.25)) & 3;
}
