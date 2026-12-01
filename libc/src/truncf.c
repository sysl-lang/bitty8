/* truncf: trunc of the float x, through the double it converts to exactly (C99 §7.12.9.8). */
#include <math.h>

double __b8_integral(double x, int mode);

float truncf(float x)
{
    return (float)__b8_integral(x, 0);
}
