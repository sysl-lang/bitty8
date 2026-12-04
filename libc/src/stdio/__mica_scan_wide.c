/* __mica_scan_wide: the store of a %lc, %ls or %l[ of the scanf family and of every c, s or [ of the
   wscanf family (C99 §7.19.6.2p12, §7.24.2.2p12, docs/libc.md § Formatted input), for __mica_scan,
   which reaches it through __mica_scan_wide_hook, and for __mica_wscan, which calls it. The bytes of
   a scanf family conversion are gathered a multibyte character at a time, as mbrtowc reads them, each
   stored as its wide character; a wide character of a wscanf family conversion is stored as itself
   with l and else as the bytes of its multibyte character, as wcrtomb makes them. A surrogate, an
   ill-formed sequence and a character the conversion's end cuts are encoding errors. */
#include <errno.h>
#include <limits.h>
#include "__stdio.h"

int __mica_scan_wide(int c, char *p, size_t *k, int mode)
{
    /* The character the bytes read so far begin, which only a conversion's end leaves. */
    static mbstate_t st;
    char b[MB_LEN_MAX];
    wchar_t wc = (wchar_t)c;
    size_t n;

    if (c == EOF) {
        if (!st.__need)
            return 0;
        st.__need = 0;
        errno = EILSEQ;
        return -1;
    }
    if (mode & 2) {
        if (!(mode & 1)) {
            n = wcrtomb(p ? p + *k : b, wc, 0);
            if (n == (size_t)-1)
                return -1;
            *k += n;
            return 0;
        }
    } else {
        b[0] = (char)c;
        n = mbrtowc(&wc, b, 1, &st);
        if (n == (size_t)-1)
            return -1;
        if (n == (size_t)-2)
            return 0;
    }
    if (p)
        ((wchar_t *)p)[*k] = wc;
    ++*k;
    return 0;
}
