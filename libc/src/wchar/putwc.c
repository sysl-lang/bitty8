/* putwc: fputwc, a function rather than a macro (C99 §7.24.3.8). */
#include <stdio.h>
#include <wchar.h>

wint_t putwc(wchar_t c, FILE *f)
{
    return fputwc(c, f);
}
