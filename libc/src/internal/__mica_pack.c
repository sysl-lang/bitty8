/* __mica_pack: an exact binary value rounded once into binary64 or binary32 (docs/libc.md § Floating
   point). Every member that computes a result exactly — strtod, fma, scalbn — ends here, so each
   rounds once, to nearest with ties to even, the subnormals included. */
#include <errno.h>
#include "__fp.h"

unsigned long long __mica_pack(unsigned long long q, int e, int neg, int single)
{
    /* The fraction's bits, the exponent of the least subnormal's unit (negated), the greatest
       exponent of a finite value's unit, and the infinity. */
    int frac = single ? 23 : 52;
    int low = single ? 149 : 1074;
    int high = single ? 104 : 971;
    unsigned long long inf = single ? __MICA_FEXP : __MICA_DEXP;
    unsigned long long sign = neg ? (single ? __MICA_FSIGN : __MICA_DSIGN) : 0;
    unsigned long long m, rest, half, bits;
    int drop;

    if (!q)
        return sign;
    /* q · 2^e with q's top bit set: the significand keeps frac + 1 bits and drops the rest, more where
       the value is below the normal range. */
    while (!(q >> 56)) {
        q <<= 8;
        e -= 8;
    }
    while (!(q >> 63)) {
        q += q;
        e--;
    }
    drop = 63 - frac;
    if (e + drop < -low)
        drop = -low - e;
    if (drop > 64) {
        m = 0;
        rest = 1;
    } else if (drop == 64) {
        /* Half the least subnormal or more: a tie rounds to the even 0. */
        m = q > 0x8000000000000000ull;
        rest = 1;
    } else {
        half = 1ull << (drop - 1);
        rest = q & (half + half - 1);
        m = q >> drop;
        if (rest > half || (rest == half && (m & 1)))
            m++;
    }
    e += drop;
    if (e > high) {
        errno = ERANGE;
        return sign | inf;
    }
    /* m · 2^e: a normal value's m carries the hidden bit into the exponent field, a subnormal's
       (e the least) has none, and a carry out of the significand moves the exponent up by one. */
    bits = ((unsigned long long)(e + low) << frac) + m;
    if (bits >= inf) {
        errno = ERANGE;
        return sign | inf;
    }
    if (rest && bits < (1ull << frac))
        errno = ERANGE;
    return sign | bits;
}
