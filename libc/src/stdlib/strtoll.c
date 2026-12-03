/* strtoll: the long long that s spells in base (C99 §7.20.1.4), read by __mica_strtoll. A value outside
   long long answers LLONG_MAX or LLONG_MIN, by its sign, and sets errno to ERANGE. */
#include <stdlib.h>
#include <limits.h>
#include <errno.h>

unsigned long long __mica_strtoll(const char *s, char **end, int base, int *state, int wide);

long long strtoll(const char *s, char **end, int base)
{
    int state;
    unsigned long long n = __mica_strtoll(s, end, base, &state, 0);

    if (state & 2 || n > (state ? 0x8000000000000000ull : 0x7FFFFFFFFFFFFFFFull)) {
        errno = ERANGE;
        return state & 1 ? LLONG_MIN : LLONG_MAX;
    }
    return state ? (long long)(0ull - n) : (long long)n;
}
