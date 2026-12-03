/* sscanf: vsscanf of its arguments (C99 §7.19.6.7). */
#include <stdarg.h>
#include <stdio.h>

int sscanf(const char *s, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vsscanf(s, format, ap);
    va_end(ap);
    return n;
}
