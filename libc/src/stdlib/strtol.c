/* strtol: the long that s spells in base (C99 §7.20.1.4), read by __mica_strto. A value outside long
   answers LONG_MAX or LONG_MIN, by its sign, and sets errno to ERANGE. */
#include <stdlib.h>
#include <limits.h>
#include <errno.h>

unsigned long __mica_strto(const char *s, char **end, int base, int *state, int wide);

long strtol(const char *s, char **end, int base)
{
    int state;
    unsigned long n = __mica_strto(s, end, base, &state, 0);

    if (state & 2 || n > (state ? 0x80000000ul : 0x7FFFFFFFul)) {
        errno = ERANGE;
        return state & 1 ? LONG_MIN : LONG_MAX;
    }
    return state ? (long)(0ul - n) : (long)n;
}
