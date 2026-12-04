/* vfwprintf: the formatted wide characters written to f as fputwc writes each (C99 §7.24.2.5,
   docs/libc.md § Formatted output); answers their number, or a negative value when one could not be
   written, a conversion met an encoding error or f is byte-oriented. */
#include "__stdio.h"

int vfwprintf(FILE *restrict f, const wchar_t *restrict format, __mica_va_list arg)
{
    struct __mica_wsink k;

    if (__mica_wide(f))
        return EOF;
    __MICA_WIDE_END(f);
    k.file = f;
    k.count = 0;
    return __mica_wformat(&k, format, arg);
}
