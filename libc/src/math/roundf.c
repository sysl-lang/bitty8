/* roundf: round of the float x, through the double it converts to exactly (C99 §7.12.9.6). */
#include <math.h>

double __mica_integral(double x, int mode);

float roundf(float x)
{
    return (float)__mica_integral(x, 3);
}
