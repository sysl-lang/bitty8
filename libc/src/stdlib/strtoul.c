/* strtoul: the unsigned long that s spells in base (C99 §7.20.1.4), read by __mica_strto; a minus sign
   negates it as an unsigned long. A magnitude past ULONG_MAX answers ULONG_MAX and sets errno to
   ERANGE. */
#include <stdlib.h>
#include <limits.h>
#include <errno.h>

unsigned long __mica_strto(const char *s, char **end, int base, int *state, int wide);

unsigned long strtoul(const char *s, char **end, int base)
{
    int state;
    unsigned long n = __mica_strto(s, end, base, &state, 0);

    if (state & 2) {
        errno = ERANGE;
        return ULONG_MAX;
    }
    return state ? 0ul - n : n;
}
