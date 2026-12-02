/* floorf: floor of the float x, computed on the double it converts to exactly; the integral result
   converts back exactly (C99 §7.12.9.2). */
#include <math.h>

double __mica_integral(double x, int mode);

float floorf(float x)
{
    return (float)__mica_integral(x, 1);
}
