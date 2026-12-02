/* printf: vfprintf of its arguments on stdout (C99 §7.19.6.3). */
#include <stdarg.h>
#include <stdio.h>

int printf(const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfprintf(stdout, format, ap);
    va_end(ap);
    return n;
}
