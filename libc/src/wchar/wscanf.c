/* wscanf: vfwscanf of its arguments on stdin (C99 §7.24.2.12). */
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

int wscanf(const wchar_t *restrict format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfwscanf(stdin, format, ap);
    va_end(ap);
    return n;
}
