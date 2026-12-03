/* wmemmove: n wide characters copied from s2 into s1 as if through a temporary array, so the two may
   overlap: forwards when s1 is below s2, backwards otherwise; answers s1 (C99 §7.24.4.2.4). */
#include <wchar.h>

wchar_t *wmemmove(wchar_t *s1, const wchar_t *s2, size_t n)
{
    size_t i;

    if (s1 < s2)
        for (i = 0; i < n; i++)
            s1[i] = s2[i];
    else
        while (n--)
            s1[n] = s2[n];
    return s1;
}
