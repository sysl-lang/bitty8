/* mblen: the bytes of the multibyte character at s, of at most n, as mbtowc answers them with nothing
   stored (C99 §7.20.7.1): 0 for a null s, the encoding having no shift states. */
#include <stdlib.h>

int mblen(const char *s, size_t n)
{
    return mbtowc(NULL, s, n);
}
