/* wcstof: the float that the wide string s spells (C99 §7.24.4.1.1), rounded once from the decimal
   itself by __mica_strtod, as strtof reads a string (docs/libc.md § strtod). */
#include <wchar.h>
#include "__fp.h"

unsigned long long __mica_strtod(const char *s, char **end, int single, int wide);

float wcstof(const wchar_t *restrict s, wchar_t **restrict end)
{
    union __mica_fbits v;

    v.u = (unsigned long)__mica_strtod((const char *)s, (char **)end, 1, 1);
    return v.f;
}
