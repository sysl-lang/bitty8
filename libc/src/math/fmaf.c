/* fmaf: x·y + z of floats rounded once into binary32 (C99 §7.12.13.1, F.9.10.1), in integers: the
   product of the 24-bit significands, 48 bits, is placed in 64 with its top at bit 61, and z's
   significand likewise; the one with the smaller exponent is shifted right with every bit it loses
   jammed into its last, the sum or difference is exact but for that last bit, far below the rounding
   place, and its top 32 bits, the rest jammed, go to __mica_packf, which rounds once. A NaN operand
   gives a NaN; an infinity times zero, or infinities cancelling, a NaN and EDOM; an exact zero sum is
   +0; overflow and an inexact tiny result set ERANGE. */
#include <math.h>
#include <errno.h>
#include "__math.h"

/* a shifted right by k >= 0, any bit shifted out setting the last one. */
static unsigned long long right_jam(unsigned long long a, int k)
{
    if (k > 63)
        return a != 0;
    if (k && (a << (64 - k)))
        return a >> k | 1;
    return a >> k;
}

float fmaf(float x, float y, float z)
{
    union __mica_fbits a, b, c;
    unsigned long long p, q;
    int ex, ey, ez, ep, sp, sz;

    if (x != x || y != y || z != z)
        return x + y + z;
    a.f = x;
    b.f = y;
    c.f = z;
    sp = (a.b[3] ^ b.b[3]) >> 7;
    sz = c.b[3] >> 7;
    if (__MICA_FFIELD(a) == 255 || __MICA_FFIELD(b) == 255) {
        /* An infinite product, unless a factor is 0; less an infinity of the other sign it is
           undefined too. */
        if (!(a.u << 1) || !(b.u << 1) || (__MICA_FFIELD(c) == 255 && sz != sp)) {
            errno = EDOM;
            return NAN;
        }
        return x * y;
    }
    if (__MICA_FFIELD(c) == 255)
        return z;
    /* A zero product is exactly ±0, and adding it is exact. */
    if (!(a.u << 1) || !(b.u << 1))
        return x * y + z;
    p = (unsigned long long)__mica_unpackf(x, &ex) * __mica_unpackf(y, &ey);
    ep = ex + ey;
    while (!(p >> 61)) {
        p <<= 1;
        ep--;
    }
    if (c.u << 1) {
        q = (unsigned long long)__mica_unpackf(z, &ez) << 38;
        ez -= 38;
        if (ep >= ez) {
            q = right_jam(q, ep - ez);
        } else {
            p = right_jam(p, ez - ep);
            ep = ez;
        }
        if (sp == sz) {
            p += q;
        } else if (q > p) {
            p = q - p;
            sp = sz;
        } else {
            p -= q;
            if (!p)
                return 0.0f;
        }
    }
    /* The top 32 bits, the rest jammed into the last. */
    while (!(p >> 63)) {
        p <<= 1;
        ep--;
    }
    return __mica_packf((unsigned long)(p >> 32) | ((unsigned long)p != 0), ep + 32, sp);
}
