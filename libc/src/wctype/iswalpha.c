/* iswalpha: a wide character of the alphabetic class (C99 §7.25.2.1.2): in the "C" locale, below 0x80,
   what isalpha classifies so, A-Z and a-z. */
#include <wctype.h>
#include <ctype.h>

int iswalpha(wint_t wc)
{
    return wc < 0x80 && isalpha((int)wc);
}
