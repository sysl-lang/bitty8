/* sprintf: vsprintf of its arguments (C99 §7.19.6.6). */
#include <stdarg.h>
#include <stdio.h>

int sprintf(char *s, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vsprintf(s, format, ap);
    va_end(ap);
    return n;
}
