/* remainderf: remainder of floats, through the doubles they convert to exactly; the exact result is a
   float (C99 §7.12.10.2). */
#include <math.h>

float remainderf(float x, float y)
{
    return (float)remainder(x, y);
}
