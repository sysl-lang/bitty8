/* nextafterf: the next float after x toward y, as nextafter (C99 §7.12.11.3). */
#include <math.h>
#include <errno.h>
#include "__fp.h"

float nextafterf(float x, float y)
{
    union __b8_fbits v;

    if (x != x || y != y)
        return x + y;
    if (x == y)
        return y;
    v.f = x;
    if (x == 0)
        v.u = 1;
    else if ((x < y) == (x > 0))
        v.u++;
    else
        v.u--;
    if (x == 0)
        v.f = y > 0 ? v.f : -v.f;
    if ((v.u & __B8_FEXP) == __B8_FEXP || !(v.u & __B8_FEXP))
        errno = ERANGE;
    return v.f;
}
