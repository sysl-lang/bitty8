/* fmaxf: the greater of the floats x and y, as fmax (C99 §7.12.12.2). */
#include <math.h>
#include "__fp.h"

float fmaxf(float x, float y)
{
    union __mica_fbits v;

    if (x != x)
        return y;
    if (y != y)
        return x;
    v.f = x;
    return x > y || (x == y && !(v.b[3] & 0x80)) ? x : y;
}
