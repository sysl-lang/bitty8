/* fabsf: |x|, the sign bit cleared, a NaN's too (C99 §7.12.7.2). */
#include <math.h>
#include "__fp.h"

float fabsf(float x)
{
    union __mica_fbits v;

    v.f = x;
    v.b[3] &= 0x7F;
    return v.f;
}
