/* fmodf: fmod of floats, computed on the doubles they convert to exactly; the exact result is a float
   (C99 §7.12.10.1). */
#include <math.h>

float fmodf(float x, float y)
{
    return (float)fmod(x, y);
}
