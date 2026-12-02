/* strtoimax: the intmax_t that s spells in base (C99 §7.8.2.3): intmax_t is long long, so strtoll's
   answer, ERANGE and all. */
#include <inttypes.h>
#include <stdlib.h>

intmax_t strtoimax(const char *s, char **end, int base)
{
    return strtoll(s, end, base);
}
