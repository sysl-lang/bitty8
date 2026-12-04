/* getwchar: fgetwc of stdin (C99 §7.24.3.7). */
#include <stdio.h>
#include <wchar.h>

wint_t getwchar(void)
{
    return fgetwc(stdin);
}
