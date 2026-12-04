/* vswscanf: the directives of the wide format executed by __mica_wscan over the wide string s, its
   null wide character the end of the input (C99 §7.24.2.8, docs/libc.md § Formatted input); answers
   the input items assigned, or EOF for an input failure before the first conversion. */
#include "__stdio.h"

int vswscanf(const wchar_t *restrict s, const wchar_t *restrict format, __mica_va_list arg)
{
    struct __mica_wscan in;

    in.file = 0;
    in.s = s;
    in.count = 0;
    return __mica_wscan(&in, format, arg);
}
