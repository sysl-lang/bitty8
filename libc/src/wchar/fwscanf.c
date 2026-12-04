/* fwscanf: vfwscanf of its arguments (C99 §7.24.2.2). */
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

int fwscanf(FILE *restrict f, const wchar_t *restrict format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfwscanf(f, format, ap);
    va_end(ap);
    return n;
}
