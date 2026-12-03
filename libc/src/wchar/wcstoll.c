/* wcstoll: the long long that the wide string s spells in base (C99 §7.24.4.1.2), read by
   __mica_strtoll as strtoll reads a string. A value outside long long answers LLONG_MAX or LLONG_MIN,
   by its sign, and sets errno to ERANGE. */
#include <wchar.h>
#include <limits.h>
#include <errno.h>

unsigned long long __mica_strtoll(const char *s, char **end, int base, int *state, int wide);

long long wcstoll(const wchar_t *restrict s, wchar_t **restrict end, int base)
{
    int state;
    unsigned long long n = __mica_strtoll((const char *)s, (char **)end, base, &state, 1);

    if (state & 2 || n > (state ? 0x8000000000000000ull : 0x7FFFFFFFFFFFFFFFull)) {
        errno = ERANGE;
        return state & 1 ? LLONG_MIN : LLONG_MAX;
    }
    return state ? (long long)(0ull - n) : (long long)n;
}
