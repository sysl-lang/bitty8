/* ilogbf: ilogb of the float x, through the double it converts to exactly, a subnormal float being a
   normal double with the same exponent (C99 §7.12.6.5). */
#include <math.h>

int ilogbf(float x)
{
    return ilogb(x);
}
