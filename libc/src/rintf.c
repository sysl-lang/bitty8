/* rintf: rint of the float x, through the double it converts to exactly (C99 §7.12.9.4); nearbyintf
   is the same function. */
#include <math.h>

double __b8_integral(double x, int mode);

float rintf(float x)
{
    return (float)__b8_integral(x, 4);
}
