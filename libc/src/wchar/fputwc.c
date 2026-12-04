/* fputwc: the wide character c written to f as its multibyte character, the UTF-8 of one to three
   bytes wcrtomb makes it (C99 §7.24.3.3, docs/libc.md § Streams); answers c, or WEOF when a write
   fails or f is byte-oriented, or when c is a surrogate, which no character encodes: that encoding
   error sets EILSEQ and, as a failed write does, the error indicator. */
#include <limits.h>
#include "__stdio.h"

wint_t fputwc(wchar_t c, FILE *f)
{
    char b[MB_LEN_MAX];
    size_t n;
    wint_t r = WEOF;

    if (__mica_wide(f))
        return WEOF;
    n = wcrtomb(b, c, &f->state);
    if (n == (size_t)-1)
        f->flags |= __MICA_ERR;
    else if (__mica_put(f, b, n) == n)
        r = c;
    __MICA_WIDE_END(f);
    return r;
}
