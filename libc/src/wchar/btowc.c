/* btowc: the wide character that the byte c is alone, in the "C" locale's UTF-8 one below 0x80 and
   itself; WEOF for EOF and for any byte from 0x80 up, which begins or continues a longer character
   (C99 §7.24.6.1.1). */
#include <wchar.h>

wint_t btowc(int c)
{
    return c >= 0 && c < 0x80 ? (wint_t)c : WEOF;
}
