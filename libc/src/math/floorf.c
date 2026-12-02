/* floorf: floor of the float x, on its own bits by __mica_integralf (C99 §7.12.9.2). */
#include <math.h>
#include "__math.h"

float floorf(float x)
{
    return __mica_integralf(x, 1);
}
