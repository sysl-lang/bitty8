/* fma: x·y + z rounded once (C99 §7.12.13.1), by __mica_fma. */
#include <math.h>
#include "__fp.h"

unsigned long long __mica_fma(double x, double y, double z, int single);

double fma(double x, double y, double z)
{
    union __mica_dbits v;

    v.u = __mica_fma(x, y, z, 0);
    return v.d;
}
