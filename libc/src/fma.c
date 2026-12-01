/* fma: x·y + z rounded once (C99 §7.12.13.1), by __b8_fma. */
#include <math.h>
#include "__fp.h"

unsigned long long __b8_fma(double x, double y, double z, int single);

double fma(double x, double y, double z)
{
    union __b8_dbits v;

    v.u = __b8_fma(x, y, z, 0);
    return v.d;
}
