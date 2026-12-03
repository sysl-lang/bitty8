/* wcstod: the double that the wide string s spells (C99 §7.24.4.1.1), read by __mica_strtod as strtod
   reads a string: rounded once, ties to even; ±HUGE_VAL and ERANGE past the largest double; ERANGE for
   a subnormal or zero result that is not exact (docs/libc.md § strtod). */
#include <wchar.h>
#include "__fp.h"

unsigned long long __mica_strtod(const char *s, char **end, int single, int wide);

double wcstod(const wchar_t *restrict s, wchar_t **restrict end)
{
    union __mica_dbits v;

    v.u = __mica_strtod((const char *)s, (char **)end, 0, 1);
    return v.d;
}
