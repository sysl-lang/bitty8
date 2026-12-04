/* getwc: fgetwc, a function rather than a macro (C99 §7.24.3.6). */
#include <stdio.h>
#include <wchar.h>

wint_t getwc(FILE *f)
{
    return fgetwc(f);
}
