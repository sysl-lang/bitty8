/* modff: modf of the float x, through the double it converts to exactly; both parts are floats (C99
   §7.12.6.12). */
#include <math.h>

float modff(float x, float *ip)
{
    double i;
    float f = (float)modf(x, &i);

    *ip = (float)i;
    return f;
}
