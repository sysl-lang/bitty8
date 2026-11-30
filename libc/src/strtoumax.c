/* strtoumax: the uintmax_t that s spells in base (C99 §7.8.2.3): uintmax_t is unsigned long long, so
   strtoull's answer, ERANGE and all. */
#include <inttypes.h>
#include <stdlib.h>

uintmax_t strtoumax(const char *s, char **end, int base)
{
    return strtoull(s, end, base);
}
