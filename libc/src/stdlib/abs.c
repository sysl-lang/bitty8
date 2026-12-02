/* abs: the absolute value of j (C99 §7.20.6.1); abs(INT_MIN) is not representable, so undefined. */
#include <stdlib.h>

int abs(int j)
{
    return j < 0 ? -j : j;
}
