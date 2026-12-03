/* wcscat: s2, its null wide character too, copied over s1's null one; answers s1 (C99 §7.24.4.3.1). */
#include <wchar.h>

wchar_t *wcscat(wchar_t *restrict s1, const wchar_t *restrict s2)
{
    wchar_t *d = s1;

    while (*d)
        d++;
    while ((*d++ = *s2++))
        ;
    return s1;
}
