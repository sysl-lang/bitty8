/* mbstowcs: the multibyte string s converted to at most n wide characters in pwcs, as mbsrtowcs
   converts it from the initial state (C99 §7.20.8.1): the wide characters but the null one, or
   (size_t)-1 at a byte sequence that is no character. */
#include <stdlib.h>
#include <wchar.h>

size_t mbstowcs(wchar_t *restrict pwcs, const char *restrict s, size_t n)
{
    mbstate_t st = { 0, 0 };
    const char *p = s;

    return mbsrtowcs(pwcs, &p, n, &st);
}
