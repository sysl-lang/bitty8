/* __mica_remainder: x - n·y, exact, n the quotient x/y truncated (fmod) or, when nearest, rounded to
   nearest with ties to even (remainder, remquo). *quo is the low 15 bits of |n| with the sign of x/y
   (C99 §7.12.10, F.9.7). A NaN operand gives a NaN; an infinite x or a zero y a NaN and EDOM; an
   infinite y, or a zero x, gives x. The quotient is found bit by bit over the exponents' difference,
   on the 53-bit significands, so nothing is rounded. */
#include <errno.h>
#include "__fp.h"

double __mica_remainder(double x, double y, int nearest, int *quo)
{
    union __mica_dbits a, b;
    unsigned long long mx, my, r;
    unsigned q = 0;
    int ex, ey, neg, flip = 0;

    a.d = x;
    b.d = y;
    *quo = 0;
    if (x != x || y != y)
        return x + y;
    if (__MICA_DFIELD(a.u) == 0x7FF || !(b.u << 1)) {
        errno = EDOM;
        a.u = __MICA_DNAN;
        return a.d;
    }
    if (__MICA_DFIELD(b.u) == 0x7FF || !(a.u << 1))
        return x;
    neg = a.b[7] >> 7;
    mx = __mica_unpack(a.u, &ex);
    my = __mica_unpack(b.u, &ey);
    if (ex < ey) {
        /* |x| < |y|: n is 0, or 1 when x is nearer y than 0, which takes ex one below ey. */
        if (!nearest || ex != ey - 1 || mx <= my)
            return x;
        r = my + my - mx;
        ey = ex;
        q = 1;
        flip = 1;
    } else {
        r = mx;
        for (ex -= ey; ex > 0; ex--) {
            if (r >= my) {
                r -= my;
                q++;
            }
            r += r;
            q += q;
        }
        if (r >= my) {
            r -= my;
            q++;
        }
        if (nearest && (r + r > my || (r + r == my && (q & 1)))) {
            r = my - r;
            q++;
            flip = 1;
        }
    }
    *quo = (int)(q & 0x7FFF);
    if ((a.b[7] ^ b.b[7]) & 0x80)
        *quo = -*quo;
    if (!r) {
        a.u &= __MICA_DSIGN;
        return a.d;
    }
    a.u = __mica_pack(r, ey, neg ^ flip, 0);
    return a.d;
}
