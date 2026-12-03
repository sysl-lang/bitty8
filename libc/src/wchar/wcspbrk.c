/* wcspbrk: the first wide character of s1 that is in s2, or a null pointer (C99 §7.24.4.5.3). */
#include <wchar.h>

wchar_t *wcspbrk(const wchar_t *s1, const wchar_t *s2)
{
    s1 += wcscspn(s1, s2);
    return *s1 ? (wchar_t *)s1 : NULL;
}
