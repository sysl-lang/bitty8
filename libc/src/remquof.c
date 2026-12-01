/* remquof: remquo of floats, through the doubles they convert to exactly (C99 §7.12.10.3). */
#include <math.h>

float remquof(float x, float y, int *quo)
{
    return (float)remquo(x, y, quo);
}
