/* vswprintf: at most n - 1 formatted wide characters stored at s and a null wide character after them
   when n > 0 (C99 §7.24.2.7, docs/libc.md § Formatted output); answers their number, or a negative
   value when the whole output would have taken n or more — unlike vsnprintf — or a conversion met an
   encoding error. */
#include "__stdio.h"

int vswprintf(wchar_t *restrict s, size_t n, const wchar_t *restrict format, __mica_va_list arg)
{
    struct __mica_wsink k;
    int r;

    k.at = s;
    k.room = n ? n - 1 : 0;
    k.file = 0;
    k.count = 0;
    r = __mica_wformat(&k, format, arg);
    if (n)
        *k.at = 0;
    return (size_t)r < n ? r : -1;
}
