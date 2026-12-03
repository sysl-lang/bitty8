/* wcstoull: the unsigned long long that the wide string s spells in base (C99 §7.24.4.1.2), read by
   __mica_strtoll as strtoull reads a string; a minus sign negates it as an unsigned long long. A
   magnitude past ULLONG_MAX answers ULLONG_MAX and sets errno to ERANGE. */
#include <wchar.h>
#include <limits.h>
#include <errno.h>

unsigned long long __mica_strtoll(const char *s, char **end, int base, int *state, int wide);

unsigned long long wcstoull(const wchar_t *restrict s, wchar_t **restrict end, int base)
{
    int state;
    unsigned long long n = __mica_strtoll((const char *)s, (char **)end, base, &state, 1);

    if (state & 2) {
        errno = ERANGE;
        return ULLONG_MAX;
    }
    return state ? 0ull - n : n;
}
