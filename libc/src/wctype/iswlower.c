/* iswlower: a lower-case wide character (C99 §7.25.2.1.7): in the "C" locale, below 0x80, what
   islower classifies so, a-z. */
#include <wctype.h>
#include <ctype.h>

int iswlower(wint_t wc)
{
    return wc < 0x80 && islower((int)wc);
}
