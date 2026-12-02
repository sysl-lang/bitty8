/* rintf: rint of the float x, through the double it converts to exactly (C99 §7.12.9.4); nearbyintf
   is the same function. */
#include <math.h>

double __mica_integral(double x, int mode);

float rintf(float x)
{
    return (float)__mica_integral(x, 4);
}
