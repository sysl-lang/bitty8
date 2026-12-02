/* __mica_scaledf: (hi + lo) · 2^n rounded into binary32 by __mica_packf, hi + lo a pair whose sum is
   finite and nonzero. The sum y is rounded to a float first; when the value stands for something
   else (`inexact`), a bit just beyond y's last is put in on the side the pair's remainder lies, or
   above when it is 0, so a result in the subnormals rounds as the value would, nearly always, and
   sets ERANGE whatever the rounding drops (docs/libc.md § Range errors). */
#include "__math.h"

float __mica_scaledf(float hi, float lo, int n, int inexact)
{
    union __mica_fbits v;
    unsigned long m;
    float d;
    int field;

    v.f = hi + lo;
    d = lo - (v.f - hi);
    field = __MICA_FFIELD(v);
    m = v.u & 0x7FFFFF;
    if (field)
        m |= 0x800000;
    else
        field = 1;
    if (n > 300)
        n = 300;
    if (n < -300)
        n = -300;
    m <<= 8;
    if (inexact)
        m += (d < 0.0f) == (v.f > 0.0f) && d != 0.0f ? -1 : 1;
    return __mica_packf(m, field - 158 + n, v.b[3] >> 7);
}
