/* fgetws: wide characters of f into s up to and including a new-line, at most n - 1 of them, and a
   null wide character after (C99 §7.24.3.2). Answers s; or NULL, s untouched, when the file ends
   before a character is read, n is not positive or f is byte-oriented; or NULL, what it stored left
   as it is, when a read or an encoding error stops it. With n of 1 it reads nothing and stores the
   null wide character. */
#include "__stdio.h"

wchar_t *fgetws(wchar_t *restrict s, int n, FILE *restrict f)
{
    wchar_t *p = s;
    wint_t c;

    if (n <= 0 || __mica_wide(f))
        return NULL;
    __MICA_WIDE_END(f);
    while (--n) {
        c = fgetwc(f);
        if (c == WEOF) {
            if (p == s || f->flags & __MICA_ERR)
                return NULL;
            break;
        }
        *p++ = (wchar_t)c;
        if (c == L'\n')
            break;
    }
    *p = 0;
    return s;
}
