/* towupper: a lower-case wide character's upper case; any other, WEOF included, unchanged
   (C99 §7.25.3.1.2): in the "C" locale, a-z to A-Z. */
#include <wctype.h>
#include <ctype.h>

wint_t towupper(wint_t wc)
{
    return wc < 0x80 ? (wint_t)toupper((int)wc) : wc;
}
