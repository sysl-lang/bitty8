/* wcscoll: s1 against s2 as the locale's LC_COLLATE orders them (C99 §7.24.4.4.2); the one locale is
   "C", whose order is wcscmp's, of wchar_t values. */
#include <wchar.h>

int wcscoll(const wchar_t *s1, const wchar_t *s2)
{
    return wcscmp(s1, s2);
}
