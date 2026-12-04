/* ungetwc: c pushed back onto f to be the next wide character fgetwc reads, the end-of-file indicator
   cleared (C99 §7.24.3.10, docs/libc.md § Streams). One wide character is pushed back at a time, kept
   in f's conversion state, which it leaves initial: answers c, or WEOF — nothing pushed, f unchanged —
   when c is WEOF, and when a character already waits, f cannot read or is byte-oriented. */
#include "__stdio.h"

wint_t ungetwc(wint_t c, FILE *f)
{
    wint_t r = WEOF;

    if (c == WEOF || __mica_wide(f))
        return WEOF;
    if (!__mica_in(f) && !(f->flags & __MICA_BACK)) {
        f->state.__wc = (wchar_t)c;
        f->state.__need = 0;
        f->flags = (f->flags | __MICA_BACK) & ~__MICA_EOF;
        r = c;
    }
    __MICA_WIDE_END(f);
    return r;
}
