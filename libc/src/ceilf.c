/* ceilf: ceil of the float x, through the double it converts to exactly (C99 §7.12.9.1). */
#include <math.h>

double __b8_integral(double x, int mode);

float ceilf(float x)
{
    return (float)__b8_integral(x, 2);
}
