/* fputws: the wide string s, without its null wide character, written to f as fputwc writes each
   (C99 §7.24.3.4); answers 0, or EOF when a write or an encoding error stops it or f is
   byte-oriented. */
#include "__stdio.h"

int fputws(const wchar_t *restrict s, FILE *restrict f)
{
    if (__mica_wide(f))
        return EOF;
    __MICA_WIDE_END(f);
    while (*s)
        if (fputwc(*s++, f) == WEOF)
            return EOF;
    return 0;
}
