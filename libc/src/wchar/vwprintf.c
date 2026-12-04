/* vwprintf: vfwprintf on stdout (C99 §7.24.2.9). */
#include <stdio.h>
#include <wchar.h>

int vwprintf(const wchar_t *restrict format, __mica_va_list arg)
{
    return vfwprintf(stdout, format, arg);
}
