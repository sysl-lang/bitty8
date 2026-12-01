/* fmaf: x·y + z of floats rounded once into binary32 by __b8_fma — never through a double, which
   would round twice (C99 §7.12.13.1). */
#include <math.h>
#include "__fp.h"

unsigned long long __b8_fma(double x, double y, double z, int single);

float fmaf(float x, float y, float z)
{
    union __b8_fbits v;

    v.u = (unsigned long)__b8_fma(x, y, z, 1);
    return v.f;
}
