/* vsscanf: the directives of format executed over the string s by __mica_scan, its NUL the end of
   the input (C99 §7.19.6.14, docs/libc.md § Formatted input); answers the input items assigned, or
   EOF for an input failure before the first conversion. */
#include "__stdio.h"

int vsscanf(const char *s, const char *format, __mica_va_list arg)
{
    struct __mica_scan in;

    in.file = 0;
    in.s = (const unsigned char *)s;
    in.count = 0;
    return __mica_scan(&in, format, arg);
}
