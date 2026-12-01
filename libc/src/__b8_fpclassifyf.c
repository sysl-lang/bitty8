/* __b8_fpclassifyf: fpclassify of a float (C99 §7.12.3.1), read from its own bits — converted to a
   double, a subnormal float would be normal. */
#include <math.h>
#include "__fp.h"

int __b8_fpclassifyf(float x)
{
    union __b8_fbits v;
    unsigned long field;

    v.f = x;
    field = v.u & __B8_FEXP;
    if (field == __B8_FEXP)
        return v.u & 0x007FFFFFul ? FP_NAN : FP_INFINITE;
    if (!field)
        return v.u << 1 ? FP_SUBNORMAL : FP_ZERO;
    return FP_NORMAL;
}
