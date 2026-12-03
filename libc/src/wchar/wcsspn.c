/* wcsspn: the length of s1's first stretch made only of wide characters in s2 (C99 §7.24.4.5.5). */
#include <wchar.h>

size_t wcsspn(const wchar_t *s1, const wchar_t *s2)
{
    size_t n = 0;
    const wchar_t *p;

    for (; s1[n]; n++) {
        for (p = s2; *p && *p != s1[n]; p++)
            ;
        if (!*p)
            break;
    }
    return n;
}
