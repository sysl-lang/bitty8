/* wcsncat: at most n wide characters of s2, up to its null one, copied over s1's null one, and a null
   wide character after them always; answers s1 (C99 §7.24.4.3.2). */
#include <wchar.h>

wchar_t *wcsncat(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n)
{
    wchar_t *d = s1;

    while (*d)
        d++;
    for (; n && *s2; n--)
        *d++ = *s2++;
    *d = 0;
    return s1;
}
