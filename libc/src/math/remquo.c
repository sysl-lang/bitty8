/* remquo: remainder(x, y), and in *quo the low 15 bits of the quotient's magnitude with its sign
   (C99 §7.12.10.3). By __mica_remainder. */
#include <math.h>

double __mica_remainder(double x, double y, int nearest, int *quo);

double remquo(double x, double y, int *quo)
{
    return __mica_remainder(x, y, 1, quo);
}
