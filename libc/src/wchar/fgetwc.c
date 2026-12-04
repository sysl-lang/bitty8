/* fgetwc: the next wide character of f, ungetwc's first, else the multibyte character its next bytes
   make, read a byte at a time through mbrtowc with f's own conversion state (C99 §7.24.3.1, §7.19.2p6,
   docs/libc.md § Streams). Answers WEOF at the end of the file and on a failed read, both indicators
   as fgetc leaves them, and when f is byte-oriented; and for an encoding error — a byte that cannot
   begin or continue a character, read and dropped with the bytes before it, or the end of the file
   inside a character — which sets EILSEQ and the error indicator. A character the bytes read so far
   begin when a read fails stays in the state, for the next call to finish. U+FFFF, being WEOF, reads
   as WEOF with neither indicator set. */
#include <errno.h>
#include "__stdio.h"

wint_t fgetwc(FILE *f)
{
    wint_t r = WEOF;
    wchar_t wc;
    size_t k;
    char b;

    if (__mica_wide(f))
        return WEOF;
    if (f->flags & __MICA_BACK) {
        f->flags &= ~__MICA_BACK;
        r = f->state.__wc;
    } else
        for (;;) {
            if (!__mica_get(f, &b, 1)) {
                if (f->state.__need && f->flags & __MICA_EOF) {
                    f->state.__need = 0;
                    f->flags |= __MICA_ERR;
                    errno = EILSEQ;
                }
                break;
            }
            k = mbrtowc(&wc, &b, 1, &f->state);
            if (k == (size_t)-1) {
                f->flags |= __MICA_ERR;
                break;
            }
            if (k != (size_t)-2) {
                r = wc;
                break;
            }
        }
    __MICA_WIDE_END(f);
    return r;
}
