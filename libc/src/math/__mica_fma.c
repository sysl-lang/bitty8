/* __mica_fma: x·y + z rounded once, to binary64 or (single) binary32, answered as its bits (C99
   §7.12.13.1, F.9.10.1). The product's 106 bits and z are each placed in 128 bits with the top one at
   bit 125, the one with the smaller exponent shifted right with every bit it loses jammed into its
   last; the sum or difference is then exact but for that last bit, which lies far below the rounding
   place, and __mica_pack rounds it once. A NaN operand gives a NaN; an infinity times zero, or infinities
   cancelling, a NaN and EDOM; overflow and an inexact tiny result set ERANGE. */
#include <errno.h>
#include "__fp.h"

struct u128 {
    unsigned long long hi;
    unsigned long long lo;
};

/* a shifted left by k, 0 to 127. */
static void left(struct u128 *a, int k)
{
    if (k >= 64) {
        a->hi = a->lo << (k - 64);
        a->lo = 0;
    } else if (k) {
        a->hi = a->hi << k | a->lo >> (64 - k);
        a->lo <<= k;
    }
}

/* a shifted right by k, any bit shifted out setting the last one. */
static void right_jam(struct u128 *a, long k)
{
    int lost;

    if (k <= 0)
        return;
    if (k >= 128) {
        lost = (a->hi | a->lo) != 0;
        a->hi = 0;
        a->lo = lost;
        return;
    }
    if (k >= 64) {
        lost = a->lo != 0 || (k > 64 && (a->hi << (128 - k)) != 0);
        a->lo = a->hi >> (k - 64);
        a->hi = 0;
    } else {
        lost = (a->lo << (64 - k)) != 0;
        a->lo = a->lo >> k | a->hi << (64 - k);
        a->hi >>= k;
    }
    a->lo |= lost;
}

/* The position of a's top bit; a is not zero. */
static int top(const struct u128 *a)
{
    unsigned long long w = a->hi ? a->hi : a->lo;
    int t = a->hi ? 127 : 63;

    while (!(w >> 63)) {
        w += w;
        t--;
    }
    return t;
}

/* The bits of the double r in the format asked for. */
static unsigned long long result(double r, int single)
{
    union __mica_dbits d;
    union __mica_fbits f;

    if (!single) {
        d.d = r;
        return d.u;
    }
    f.f = (float)r;
    return f.u;
}

unsigned long long __mica_fma(double x, double y, double z, int single)
{
    union __mica_dbits a, b, c;
    struct u128 p, s;
    unsigned long long mx, my, mz, xh, xl, yh, yl, mid;
    int ex, ey, ez, sp, sz, t, neg;
    long ep;

    a.d = x;
    b.d = y;
    c.d = z;
    if (x != x || y != y || z != z)
        return result(x + y + z, single);
    sp = (a.b[7] ^ b.b[7]) >> 7;
    sz = c.b[7] >> 7;
    if (__MICA_DFIELD(a.u) == 0x7FF || __MICA_DFIELD(b.u) == 0x7FF) {
        /* An infinite product, unless a factor is 0; less an infinity of the other sign it is
           undefined too. */
        if (!(a.u << 1) || !(b.u << 1) || (__MICA_DFIELD(c.u) == 0x7FF && sz != sp)) {
            errno = EDOM;
            a.u = __MICA_DNAN;
            return result(a.d, single);
        }
        return result(x * y, single);
    }
    if (__MICA_DFIELD(c.u) == 0x7FF)
        return result(z, single);
    /* A zero product is exactly ±0, and adding it is exact. */
    if (!(a.u << 1) || !(b.u << 1))
        return result(x * y + z, single);

    mx = __mica_unpack(a.u, &ex);
    my = __mica_unpack(b.u, &ey);
    xh = mx >> 32;
    xl = mx & 0xFFFFFFFFull;
    yh = my >> 32;
    yl = my & 0xFFFFFFFFull;
    mid = xh * yl + xl * yh;
    p.lo = xl * yl;
    p.hi = xh * yh + (mid >> 32);
    mid <<= 32;
    p.lo += mid;
    p.hi += p.lo < mid;
    t = top(&p);
    left(&p, 125 - t);
    ep = (long)ex + ey - (125 - t);
    neg = sp;

    if (!(c.u << 1))
        s = p;
    else {
        struct u128 q;

        mz = __mica_unpack(c.u, &ez);
        q.hi = mz << 9;
        q.lo = 0;
        ez -= 73;
        if (ep >= ez)
            right_jam(&q, ep - ez);
        else {
            right_jam(&p, ez - ep);
            ep = ez;
        }
        if (sp == sz) {
            s.lo = p.lo + q.lo;
            s.hi = p.hi + q.hi + (s.lo < p.lo);
        } else {
            if (q.hi > p.hi || (q.hi == p.hi && q.lo > p.lo)) {
                s = p;
                p = q;
                q = s;
                neg = sz;
            }
            s.lo = p.lo - q.lo;
            s.hi = p.hi - q.hi - (p.lo < q.lo);
            if (!s.hi && !s.lo)
                return 0;
        }
    }
    /* The top 64 bits of s, the rest jammed into the last. */
    t = top(&s);
    if (t > 63) {
        right_jam(&s, t - 63);
        ep += t - 63;
    } else {
        left(&s, 63 - t);
        ep -= 63 - t;
    }
    return __mica_pack(s.lo, (int)ep, neg, single);
}
