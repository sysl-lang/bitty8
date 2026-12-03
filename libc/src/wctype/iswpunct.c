/* iswpunct: a printing wide character that is neither a space nor alphanumeric (C99 §7.25.2.1.9): in
   the "C" locale, below 0x80, what ispunct classifies so. */
#include <wctype.h>
#include <ctype.h>

int iswpunct(wint_t wc)
{
    return wc < 0x80 && ispunct((int)wc);
}
