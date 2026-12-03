/* mbrlen: the bytes of s that complete the next multibyte character, as mbrtowc answers them with
   nothing stored (C99 §7.24.6.3.1); a null ps is this function's own state, not mbrtowc's. */
#include <wchar.h>

size_t mbrlen(const char *restrict s, size_t n, mbstate_t *restrict ps)
{
    static mbstate_t own;

    return mbrtowc(NULL, s, n, ps ? ps : &own);
}
