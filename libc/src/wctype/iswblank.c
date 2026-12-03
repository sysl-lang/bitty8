/* iswblank: a standard blank wide character (C99 §7.25.2.1.3): in the "C" locale, below 0x80, what
   isblank classifies so, space and horizontal tab. */
#include <wctype.h>
#include <ctype.h>

int iswblank(wint_t wc)
{
    return wc < 0x80 && isblank((int)wc);
}
