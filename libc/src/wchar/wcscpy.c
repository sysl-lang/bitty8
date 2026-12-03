/* wcscpy: s2, its null wide character too, copied into s1; answers s1 (C99 §7.24.4.2.1). */
#include <wchar.h>

wchar_t *wcscpy(wchar_t *restrict s1, const wchar_t *restrict s2)
{
    wchar_t *d = s1;

    while ((*d++ = *s2++))
        ;
    return s1;
}
