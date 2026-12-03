/* iswprint: a printing wide character (C99 §7.25.2.1.8): in the "C" locale, below 0x80, what isprint
   classifies so, space to ~. */
#include <wctype.h>
#include <ctype.h>

int iswprint(wint_t wc)
{
    return wc < 0x80 && isprint((int)wc);
}
