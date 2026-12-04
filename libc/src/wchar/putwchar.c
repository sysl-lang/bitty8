/* putwchar: fputwc on stdout (C99 §7.24.3.9). */
#include <stdio.h>
#include <wchar.h>

wint_t putwchar(wchar_t c)
{
    return fputwc(c, stdout);
}
