/* wmemchr: the first c among the n wide characters at s, or a null pointer (C99 §7.24.4.5.8). */
#include <wchar.h>

wchar_t *wmemchr(const wchar_t *s, wchar_t c, size_t n)
{
    for (; n; n--, s++)
        if (*s == c)
            return (wchar_t *)s;
    return NULL;
}
