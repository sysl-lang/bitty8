/* mbtowc: the bytes of the multibyte character at s, of at most n, its wide character stored in *pwc
   where pwc is not null; 0 for a null character; -1 for bytes that are not, or not yet, a whole
   character (C99 §7.20.7.2). Each call is mbrtowc's from the initial state, the "C" locale's UTF-8
   having no shift states, so a null s answers 0. */
#include <stdlib.h>
#include <wchar.h>

int mbtowc(wchar_t *restrict pwc, const char *restrict s, size_t n)
{
    mbstate_t st = { 0, 0 };
    size_t r;

    if (!s)
        return 0;
    r = mbrtowc(pwc, s, n, &st);
    return r > MB_CUR_MAX ? -1 : (int)r;
}
