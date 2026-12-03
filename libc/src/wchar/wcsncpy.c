/* wcsncpy: n wide characters written into s1 — s2's up to its null one, then null wide characters to
   make up n — so s1 has no null one when s2 is n or longer; answers s1 (C99 §7.24.4.2.2). */
#include <wchar.h>

wchar_t *wcsncpy(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n)
{
    size_t i;

    for (i = 0; i < n && s2[i]; i++)
        s1[i] = s2[i];
    for (; i < n; i++)
        s1[i] = 0;
    return s1;
}
