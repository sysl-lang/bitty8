/* wcsrchr: the last c in s, its null wide character searched too, or a null pointer
   (C99 §7.24.4.5.4). */
#include <wchar.h>

wchar_t *wcsrchr(const wchar_t *s, wchar_t c)
{
    const wchar_t *last = NULL;

    for (;; s++) {
        if (*s == c)
            last = s;
        if (!*s)
            return (wchar_t *)last;
    }
}
