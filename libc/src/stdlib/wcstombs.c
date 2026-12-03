/* wcstombs: the wide string pwcs converted to at most n bytes of multibyte characters in s, as
   wcsrtombs converts it (C99 §7.20.8.2): the bytes but the null one, or (size_t)-1 at a surrogate. */
#include <stdlib.h>
#include <wchar.h>

size_t wcstombs(char *restrict s, const wchar_t *restrict pwcs, size_t n)
{
    const wchar_t *p = pwcs;

    return wcsrtombs(s, &p, n, NULL);
}
