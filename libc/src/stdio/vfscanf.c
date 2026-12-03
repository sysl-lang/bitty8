/* vfscanf: the directives of format executed over f by __mica_scan (C99 §7.19.6.9, docs/libc.md
   § Formatted input); answers the input items assigned, or EOF for an input failure before the first
   conversion. A character read past an input item is pushed back onto f, to be read next. */
#include "__stdio.h"

int vfscanf(FILE *f, const char *format, __mica_va_list arg)
{
    struct __mica_scan in;

    in.file = f;
    in.count = 0;
    return __mica_scan(&in, format, arg);
}
