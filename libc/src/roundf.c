/* roundf: round of the float x, through the double it converts to exactly (C99 §7.12.9.6). */
#include <math.h>

double __b8_integral(double x, int mode);

float roundf(float x)
{
    return (float)__b8_integral(x, 3);
}
