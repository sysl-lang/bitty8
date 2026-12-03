/* wcsstr: the first place s2's wide characters, but its null one, stand in s1, or a null pointer; s1
   itself when s2 is empty (C99 §7.24.4.5.6). */
#include <wchar.h>

wchar_t *wcsstr(const wchar_t *s1, const wchar_t *s2)
{
    size_t i;

    for (;; s1++) {
        for (i = 0; s2[i] && s1[i] == s2[i]; i++)
            ;
        if (!s2[i])
            return (wchar_t *)s1;
        if (!*s1)
            return NULL;
    }
}
