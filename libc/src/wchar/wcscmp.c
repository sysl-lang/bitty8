/* wcscmp: s1 against s2 by their first differing wide characters, compared as wchar_t values, which
   are unsigned: negative, 0 or positive as s1 is below, equal to or above s2 (C99 §7.24.4.4.1). */
#include <wchar.h>

int wcscmp(const wchar_t *s1, const wchar_t *s2)
{
    for (; *s1 == *s2; s1++, s2++)
        if (!*s1)
            return 0;
    return *s1 < *s2 ? -1 : 1;
}
