/* fscanf: vfscanf of its arguments (C99 §7.19.6.2). */
#include <stdarg.h>
#include <stdio.h>

int fscanf(FILE *f, const char *format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vfscanf(f, format, ap);
    va_end(ap);
    return n;
}
