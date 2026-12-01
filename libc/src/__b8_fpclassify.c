/* __b8_fpclassify: fpclassify of a double or a long double (C99 §7.12.3.1), read from the bits. */
#include <math.h>
#include "__fp.h"

int __b8_fpclassify(double x)
{
    union __b8_dbits v;
    int field;

    v.d = x;
    field = __B8_DFIELD(v.u);
    if (field == 0x7FF)
        return v.u & __B8_DFRAC ? FP_NAN : FP_INFINITE;
    if (!field)
        return v.u << 1 ? FP_SUBNORMAL : FP_ZERO;
    return FP_NORMAL;
}
