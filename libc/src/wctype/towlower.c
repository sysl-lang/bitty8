/* towlower: an upper-case wide character's lower case; any other, WEOF included, unchanged
   (C99 §7.25.3.1.1): in the "C" locale, A-Z to a-z. */
#include <wctype.h>
#include <ctype.h>

wint_t towlower(wint_t wc)
{
    return wc < 0x80 ? (wint_t)tolower((int)wc) : wc;
}
