/* iswupper: an upper-case wide character (C99 §7.25.2.1.11): in the "C" locale, below 0x80, what
   isupper classifies so, A-Z. */
#include <wctype.h>
#include <ctype.h>

int iswupper(wint_t wc)
{
    return wc < 0x80 && isupper((int)wc);
}
