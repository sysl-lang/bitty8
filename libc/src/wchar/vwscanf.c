/* vwscanf: vfwscanf on stdin (C99 §7.24.2.10). */
#include <stdio.h>
#include <wchar.h>

int vwscanf(const wchar_t *restrict format, __mica_va_list arg)
{
    return vfwscanf(stdin, format, arg);
}
