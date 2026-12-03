/* mbrtowc: the wide character that the next bytes of s complete, from the state *ps (C99 §7.24.6.3.2),
   in the "C" locale's UTF-8. A character is one byte 00-7F, a lead C2-DF and one continuation byte
   80-BF, or a lead E0-EF and two, the first A0-BF after E0 and 80-9F after ED, so that no character
   has two spellings and no surrogate D800-DFFF is one: a wchar_t holds U+0000 to U+FFFF, and a
   character past it, which F0-F4 would begin, is refused as F5-FF and 80-C1 are
   (docs/libc.md § Multibyte and wide characters).

   Of at most n bytes, the answer is 0 for a null character, the bytes that completed any other, which
   is stored in *pwc where pwc is not null; (size_t)-2 when all n were read and the character is not
   yet complete, *ps keeping it; (size_t)-1 with errno EILSEQ at the first byte that cannot continue
   it, *ps left in the initial state. A null s is a null character with nothing stored; a null ps is
   this function's own state. */
#include <wchar.h>
#include <errno.h>

size_t mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n, mbstate_t *restrict ps)
{
    static mbstate_t own;
    const unsigned char *p = (const unsigned char *)s;
    unsigned int wc, need, c;
    size_t i;

    if (!ps)
        ps = &own;
    if (!s) {
        p = (const unsigned char *)"";
        n = 1;
        pwc = NULL;
    }
    wc = ps->__wc;
    need = ps->__need;
    for (i = 0; i < n;) {
        c = p[i++];
        if (need) {
            /* The first continuation of a three-byte character rules out E0's overlongs (below
               U+0800) and ED's surrogates. */
            if ((c & 0xC0) != 0x80)
                goto bad;
            wc = wc << 6 | (c & 0x3F);
            if (need == 2 && (wc < 0x20 || (wc >= 0x360 && wc < 0x380)))
                goto bad;
            if (--need)
                continue;
        } else if (c < 0x80)
            wc = c;
        else if (c >= 0xC2 && c <= 0xDF) {
            wc = c & 0x1F;
            need = 1;
            continue;
        } else if (c >= 0xE0 && c <= 0xEF) {
            wc = c & 0x0F;
            need = 2;
            continue;
        } else
            goto bad;
        ps->__need = 0;
        if (pwc)
            *pwc = (wchar_t)wc;
        return wc ? i : 0;
    }
    ps->__wc = (unsigned short)wc;
    ps->__need = (unsigned char)need;
    return (size_t)-2;
bad:
    ps->__need = 0;
    errno = EILSEQ;
    return (size_t)-1;
}
