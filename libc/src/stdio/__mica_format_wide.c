/* __mica_format_wide: the c and s conversions of the printf family that convert between the narrow
   and the wide, and every c and s of the wprintf family (C99 §7.19.6.1p7-8, §7.24.2.1p7-8,
   docs/libc.md § Formatted output), for __format, which reaches it through __mica_wide_hook, and for
   __mica_wformat, which calls it.

   Into narrow output, %lc writes its wint_t as %ls writes a string of that one character, so %lc of
   0 writes nothing, and %ls the multibyte characters of its wide string as wcrtomb makes them, no
   more bytes than the precision and never part of a character. Into wide output, %c writes its byte
   as btowc makes it a wide character, %lc its wint_t, both even when 0, %s the wide characters of
   its multibyte string as mbrtowc reads them and %ls its wide string, no more than the precision. The
   field width counts what the output is made of, bytes or wide characters. A character wcrtomb or
   mbrtowc refuses, or a byte from 0x80 up for %c, is an encoding error: errno is EILSEQ, nothing more
   of the conversion is written, and the answer is INT_MIN, which the core ORs into its count. */
#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include "__stdio.h"

/* What the string at p — wide characters when `from_wide`, else multibyte characters ending at a null
   one — comes to in the output: wide characters when `to_wide`, else bytes, no more than prec of them
   when prec is not negative and never part of a character. Each is written through put_n when put_n
   is not null. Answers their number, or -1 for an encoding error. */
static int walk(const char *p, int from_wide, int to_wide, int prec, __mica_put_n *put_n)
{
    mbstate_t st = { 0, 0 };
    char b[MB_LEN_MAX];
    wchar_t wc;
    size_t k;
    int n = 0;

    while (n != prec) {
        if (from_wide) {
            wc = *(const wchar_t *)p;
            p += sizeof(wchar_t);
        } else {
            /* A null character ends the string, and a character it cuts is ill-formed, so no byte past
               the string is read. */
            k = mbrtowc(&wc, p, MB_LEN_MAX, &st);
            if (k == (size_t)-1)
                return -1;
            p += k;
        }
        if (!wc)
            break;
        k = 1;
        if (!to_wide && (k = wcrtomb(b, wc, &st)) == (size_t)-1)
            return -1;
        if (prec >= 0 && n + (int)k > prec)
            break;
        if (put_n) {
            if (to_wide)
                put_n((const char *)&wc, 1, 2);
            else
                put_n(b, (int)k, 1);
        }
        n += (int)k;
    }
    return n;
}

int __mica_format_wide(int c, unsigned flags, int width, int prec, __mica_va_list *ap, int mode, __mica_put_n *put_n)
{
    wchar_t one[2];
    const char *p;
    int from_wide = !(mode & 1), to_wide = mode >> 1, len, pad;

    if (c == 'c') {
        if (from_wide)
            one[0] = (wchar_t)va_arg(*ap, wint_t);
        else {
            one[0] = (unsigned char)va_arg(*ap, int);
            if (one[0] > 0x7F) {
                errno = EILSEQ;
                return INT_MIN;
            }
        }
        one[1] = 0;
        p = (const char *)one;
        from_wide = 1;
        prec = -1;
    } else {
        p = va_arg(*ap, const char *);
        if (!p) {
            p = "(null)";
            from_wide = 0;
        }
    }
    /* A c conversion into wide output writes its one character, a null one too. */
    len = c == 'c' && to_wide ? 1 : walk(p, from_wide, to_wide, prec, 0);
    if (len < 0)
        return INT_MIN;
    pad = width - len;
    if (!(flags & __MICA_LEFT)) {
        put_n(" ", pad, 0);
        pad = 0;
    }
    if (c == 'c' && to_wide)
        put_n(p, 1, 2);
    else
        walk(p, from_wide, to_wide, prec, put_n);
    put_n(" ", pad, 0);
    return 0;
}
