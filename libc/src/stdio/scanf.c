/* scanf: vfscanf of its arguments on stdin (C99 §7.19.6.4). */
#include <stdarg.h>
#include <stdio.h>

int scanf(const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfscanf(stdin, format, ap);
    va_end(ap);
    return n;
}
