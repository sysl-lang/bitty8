/* labs: the absolute value of j (C99 §7.20.6.1); labs(LONG_MIN) is not representable, so undefined. */
#include <stdlib.h>

long labs(long j)
{
    return j < 0 ? -j : j;
}
