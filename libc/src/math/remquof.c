/* remquof: remainderf(x, y), and in *quo the low 15 bits of the quotient's magnitude with its sign
   (C99 §7.12.10.3). By __mica_remainderf. */
#include <math.h>
#include "__math.h"

float remquof(float x, float y, int *quo)
{
    return __mica_remainderf(x, y, 1, quo);
}
