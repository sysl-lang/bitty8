/* wcschr: the first c in s, its null wide character searched too, or a null pointer
   (C99 §7.24.4.5.1). */
#include <wchar.h>

wchar_t *wcschr(const wchar_t *s, wchar_t c)
{
    for (;; s++) {
        if (*s == c)
            return (wchar_t *)s;
        if (!*s)
            return NULL;
    }
}
