/* ceilf: ceil of the float x, on its own bits by __mica_integralf (C99 §7.12.9.1). */
#include <math.h>
#include "__math.h"

float ceilf(float x)
{
    return __mica_integralf(x, 2);
}
