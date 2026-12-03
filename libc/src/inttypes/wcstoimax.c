/* wcstoimax: the intmax_t that the wide string s spells in base (C99 §7.8.2.4): intmax_t is long long,
   so wcstoll's answer, ERANGE and all. */
#include <inttypes.h>
#include <wchar.h>

intmax_t wcstoimax(const wchar_t *restrict s, wchar_t **restrict end, int base)
{
    return wcstoll(s, end, base);
}
