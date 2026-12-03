/* wctob: the single byte that the wide character c is, in the "C" locale's UTF-8 the characters below
   0x80; EOF for any other and for WEOF (C99 §7.24.6.1.2). */
#include <wchar.h>
#include <stdio.h>

int wctob(wint_t c)
{
    return c < 0x80 ? (int)c : EOF;
}
