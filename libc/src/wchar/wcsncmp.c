/* wcsncmp: at most n wide characters of s1 against s2's, up to a null one, compared as wcscmp compares
   them; 0 when n is 0 (C99 §7.24.4.4.3). */
#include <wchar.h>

int wcsncmp(const wchar_t *s1, const wchar_t *s2, size_t n)
{
    for (; n; n--, s1++, s2++) {
        if (*s1 != *s2)
            return *s1 < *s2 ? -1 : 1;
        if (!*s1)
            break;
    }
    return 0;
}
