/* strtoull: the unsigned long long that s spells in base (C99 §7.20.1.4), read by __mica_strtoll; a
   minus sign negates it as an unsigned long long. A magnitude past ULLONG_MAX answers ULLONG_MAX and
   sets errno to ERANGE. */
#include <stdlib.h>
#include <limits.h>
#include <errno.h>

unsigned long long __mica_strtoll(const char *s, char **end, int base, int *state, int wide);

unsigned long long strtoull(const char *s, char **end, int base)
{
    int state;
    unsigned long long n = __mica_strtoll(s, end, base, &state, 0);

    if (state & 2) {
        errno = ERANGE;
        return ULLONG_MAX;
    }
    return state ? 0ull - n : n;
}
