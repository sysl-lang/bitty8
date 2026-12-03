/* iswcntrl: a control wide character (C99 §7.25.2.1.4): in the "C" locale, below 0x80, what iscntrl
   classifies so, 0 to 31 and 127. */
#include <wctype.h>
#include <ctype.h>

int iswcntrl(wint_t wc)
{
    return wc < 0x80 && iscntrl((int)wc);
}
