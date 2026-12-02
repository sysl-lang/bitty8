/* __mica_fpclassifyf: fpclassify of a float (C99 §7.12.3.1), read from its own bits — converted to a
   double, a subnormal float would be normal. */
#include <math.h>
#include "__fp.h"

int __mica_fpclassifyf(float x)
{
    union __mica_fbits v;
    unsigned long field;

    v.f = x;
    field = v.u & __MICA_FEXP;
    if (field == __MICA_FEXP)
        return v.u & 0x007FFFFFul ? FP_NAN : FP_INFINITE;
    if (!field)
        return v.u << 1 ? FP_SUBNORMAL : FP_ZERO;
    return FP_NORMAL;
}
