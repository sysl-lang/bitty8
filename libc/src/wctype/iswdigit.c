/* iswdigit: a decimal digit wide character, 0-9 (C99 §7.25.2.1.5). */
#include <wctype.h>
#include <ctype.h>

int iswdigit(wint_t wc)
{
    return wc < 0x80 && isdigit((int)wc);
}
