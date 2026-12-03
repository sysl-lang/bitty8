/* vscanf: vfscanf on stdin (C99 §7.19.6.11). */
#include <stdio.h>

int vscanf(const char *format, __mica_va_list arg)
{
    return vfscanf(stdin, format, arg);
}
