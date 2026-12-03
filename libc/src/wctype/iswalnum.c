/* iswalnum: a wide character for which iswalpha or iswdigit is true (C99 §7.25.2.1.1): in the "C"
   locale, below 0x80, what isalnum classifies so. */
#include <wctype.h>
#include <ctype.h>

int iswalnum(wint_t wc)
{
    return wc < 0x80 && isalnum((int)wc);
}
