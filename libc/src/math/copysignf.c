/* copysignf: |x| with y's sign bit, NaNs included (C99 §7.12.11.1). */
#include <math.h>
#include "__fp.h"

float copysignf(float x, float y)
{
    union __mica_fbits v, s;

    v.f = x;
    s.f = y;
    v.b[3] = (unsigned char)((v.b[3] & 0x7F) | (s.b[3] & 0x80));
    return v.f;
}
