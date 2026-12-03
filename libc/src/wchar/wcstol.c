/* wcstol: the long that the wide string s spells in base (C99 §7.24.4.1.2), read by __mica_strto as
   strtol reads a string. A value outside long answers LONG_MAX or LONG_MIN, by its sign, and sets
   errno to ERANGE. */
#include <wchar.h>
#include <limits.h>
#include <errno.h>

unsigned long __mica_strto(const char *s, char **end, int base, int *state, int wide);

long wcstol(const wchar_t *restrict s, wchar_t **restrict end, int base)
{
    int state;
    unsigned long n = __mica_strto((const char *)s, (char **)end, base, &state, 1);

    if (state & 2 || n > (state ? 0x80000000ul : 0x7FFFFFFFul)) {
        errno = ERANGE;
        return state & 1 ? LONG_MIN : LONG_MAX;
    }
    return state ? (long)(0ul - n) : (long)n;
}
