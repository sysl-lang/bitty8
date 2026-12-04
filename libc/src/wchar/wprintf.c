/* wprintf: vfwprintf of its arguments on stdout (C99 §7.24.2.11). */
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

int wprintf(const wchar_t *restrict format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfwprintf(stdout, format, ap);
    va_end(ap);
    return n;
}
