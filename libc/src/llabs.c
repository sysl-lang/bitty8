/* llabs: the absolute value of j (C99 §7.20.6.1); llabs(LLONG_MIN) is not representable, so
   undefined. */
#include <stdlib.h>

long long llabs(long long j)
{
    return j < 0 ? -j : j;
}
