/* imaxabs: the absolute value of j (C99 §7.8.2.1); imaxabs(INTMAX_MIN) is not representable, so
   undefined. */
#include <inttypes.h>

intmax_t imaxabs(intmax_t j)
{
    return j < 0 ? -j : j;
}
