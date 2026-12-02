/* __mica_remainderf: x - n·y for floats, exact, n the quotient x/y truncated (fmodf) or, when nearest,
   rounded to nearest with ties to even (remainderf, remquof), as __mica_remainder on the 24-bit
   significands in 32-bit integers. *quo is the low 15 bits of |n| with the sign of x/y (C99 §7.12.10,
   F.9.7). A NaN operand gives a NaN; an infinite x or a zero y a NaN and EDOM; an infinite y, or a
   zero x, gives x. The quotient is found bit by bit over the exponents' difference, so nothing is
   rounded. */
#include <math.h>
#include <errno.h>
#include "__math.h"

float __mica_remainderf(float x, float y, int nearest, int *quo)
{
    union __mica_fbits a, b;
    unsigned long mx, my, r;
    unsigned q = 0;
    int ex, ey, neg, flip = 0;

    a.f = x;
    b.f = y;
    *quo = 0;
    if (x != x || y != y)
        return x + y;
    if (__MICA_FFIELD(a) == 255 || !(b.u << 1)) {
        errno = EDOM;
        return NAN;
    }
    if (__MICA_FFIELD(b) == 255 || !(a.u << 1))
        return x;
    neg = a.b[3] >> 7;
    mx = __mica_unpackf(x, &ex);
    my = __mica_unpackf(y, &ey);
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
    if ((a.b[3] ^ b.b[3]) & 0x80)
        *quo = -*quo;
    if (!r) {
        a.u &= __MICA_FSIGN;
        return a.f;
    }
    return __mica_packf(r, ey, neg ^ flip);
}
