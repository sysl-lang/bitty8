/* __b8_signbitf: signbit of a float, read from its own bits, since the conversion to double makes a
   NaN the canonical one (C99 §7.12.3.6). */
#include <math.h>
#include "__fp.h"

int __b8_signbitf(float x)
{
    union __b8_fbits v;

    v.f = x;
    return v.b[3] >> 7;
}
