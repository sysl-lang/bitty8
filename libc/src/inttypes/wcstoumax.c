/* wcstoumax: the uintmax_t that the wide string s spells in base (C99 §7.8.2.4): uintmax_t is unsigned
   long long, so wcstoull's answer, ERANGE and all. */
#include <inttypes.h>
#include <wchar.h>

uintmax_t wcstoumax(const wchar_t *restrict s, wchar_t **restrict end, int base)
{
    return wcstoull(s, end, base);
}
