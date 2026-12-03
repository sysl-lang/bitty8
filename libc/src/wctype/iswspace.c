/* iswspace: a white-space wide character (C99 §7.25.2.1.10): in the "C" locale, below 0x80, what
   isspace classifies so, space and \t \n \v \f \r. */
#include <wctype.h>
#include <ctype.h>

int iswspace(wint_t wc)
{
    return wc < 0x80 && isspace((int)wc);
}
