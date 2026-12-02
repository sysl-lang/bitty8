/* nexttowardf: the next float after x toward the long double y; y's value (as a float) when they are
   equal (C99 §7.12.11.4). long double is binary64, so y is read as its bits and compared with x's
   value written as a binary64's bits — exactly, in integers — and no floating double arithmetic is
   done. ERANGE as nextafterf. */
#include <math.h>
#include <errno.h>
#include "__math.h"

/* An unsigned key ordered as the binary64 values whose bits are u (zeros of both signs apart). */
static unsigned long long key(unsigned long long u)
{
    return u >> 63 ? ~u : u | 0x8000000000000000ull;
}

float nexttowardf(float x, long double y)
{
    union __mica_fbits v;
    union {
        long double d;
        unsigned long long u;
    } w;
    unsigned long long xd;
    unsigned long m;
    int e;

    v.f = x;
    w.d = y;
    if (x != x || (w.u << 1) > 0xFFE0000000000000ull)
        return NAN;
    if (!(v.u << 1)) {
        if (!(w.u << 1))
            return w.u >> 63 ? -0.0f : 0.0f;
        v.u = 1;
        if (w.u >> 63)
            v.b[3] |= 0x80;
        errno = ERANGE;
        return v.f;
    }
    if (__MICA_FFIELD(v) == 255) {
        xd = 0x7FF0000000000000ull;
    } else {
        m = __mica_unpackf(x, &e);
        xd = (unsigned long long)(e + 23 + 1023) << 52 | (unsigned long long)(m & 0x7FFFFF) << 29;
    }
    xd |= (unsigned long long)(v.b[3] >> 7) << 63;
    if (xd == w.u)
        return x;
    if ((key(xd) < key(w.u)) == !(v.b[3] & 0x80))
        v.u++;
    else
        v.u--;
    if ((v.u & __MICA_FEXP) == __MICA_FEXP || !(v.u & __MICA_FEXP))
        errno = ERANGE;
    return v.f;
}
