/* __mica_scale2: y · 2^n by adding n to y's exponent field, for a normal y (or 0) whose result is
   normal — the exact scalings inside the transcendental functions, without scalbn's rounding
   (docs/libc.md § Transcendental functions). */
#include "__math.h"

double __mica_scale2(double y, int n)
{
    union __mica_dbits v;
    int field;

    if (y == 0)
        return y;
    v.d = y;
    field = (((v.b[7] & 0x7F) << 4) | (v.b[6] >> 4)) + n;
    v.b[7] = (unsigned char)((v.b[7] & 0x80) | (field >> 4));
    v.b[6] = (unsigned char)((v.b[6] & 0x0F) | ((field & 15) << 4));
    return v.d;
}
