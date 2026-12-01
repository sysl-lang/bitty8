/* frexpf: frexp of the float x, through the double it converts to exactly (C99 §7.12.6.4). */
#include <math.h>

float frexpf(float x, int *e)
{
    return (float)frexp(x, e);
}
