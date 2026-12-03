/* wcslen: the wide characters of s before its null one (C99 §7.24.4.6.1). */
#include <wchar.h>

size_t wcslen(const wchar_t *s)
{
    const wchar_t *p = s;

    while (*p)
        p++;
    return (size_t)(p - s);
}
