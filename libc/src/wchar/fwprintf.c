/* fwprintf: vfwprintf of its arguments (C99 §7.24.2.1). */
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

int fwprintf(FILE *restrict f, const wchar_t *restrict format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfwprintf(f, format, ap);
    va_end(ap);
    return n;
}
