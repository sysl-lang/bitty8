/* iswxdigit: a hexadecimal digit wide character, 0-9, A-F or a-f (C99 §7.25.2.1.12). */
#include <wctype.h>
#include <ctype.h>

int iswxdigit(wint_t wc)
{
    return wc < 0x80 && isxdigit((int)wc);
}
