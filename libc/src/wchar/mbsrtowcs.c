/* mbsrtowcs: the multibyte string at *src converted to wide characters from the state *ps, as mbrtowc
   converts each, and stored in dst — at most len of them, its null wide character among them — where
   dst is not null (C99 §7.24.6.4.1). The answer is the wide characters converted but the null one, or
   (size_t)-1 with errno EILSEQ at a byte sequence that is no character. Where dst is not null, *src
   becomes a null pointer at the null character, the state then the initial one, or else the address
   past the last character converted: where len ran out, or at the start of the bad sequence. With a
   null dst, len is not read and *src not changed. A null ps is this function's own state. */
#include <wchar.h>
#include <limits.h>

size_t mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len, mbstate_t *restrict ps)
{
    static mbstate_t own;
    const char *s = *src;
    wchar_t wc;
    size_t n = 0, r;

    if (!ps)
        ps = &own;
    for (; !dst || n < len; n++) {
        /* A character's bytes end at the null one at the latest, which no character continues. */
        r = mbrtowc(&wc, s, MB_LEN_MAX, ps);
        if (r == (size_t)-1) {
            if (dst)
                *src = s;
            return r;
        }
        if (dst)
            dst[n] = wc;
        if (!r) {
            if (dst)
                *src = NULL;
            return n;
        }
        s += r;
    }
    *src = s;
    return n;
}
