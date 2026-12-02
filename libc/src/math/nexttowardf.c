/* nexttowardf: the next float after x toward the long double y; y converted to float when they are
   equal (C99 §7.12.11.4). */
#include <math.h>
#include <errno.h>
#include "__fp.h"

float nexttowardf(float x, long double y)
{
    union __mica_fbits v;

    if (x != x || y != y)
        return (float)(x + y);
    if (x == y)
        return (float)y;
    v.f = x;
    if (x == 0)
        v.u = 1;
    else if ((x < y) == (x > 0))
        v.u++;
    else
        v.u--;
    if (x == 0)
        v.f = y > 0 ? v.f : -v.f;
    if ((v.u & __MICA_FEXP) == __MICA_FEXP || !(v.u & __MICA_FEXP))
        errno = ERANGE;
    return v.f;
}
