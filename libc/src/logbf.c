/* logbf: logb of the float x, through the double it converts to exactly (C99 §7.12.6.11). */
#include <math.h>

float logbf(float x)
{
    return (float)logb(x);
}
