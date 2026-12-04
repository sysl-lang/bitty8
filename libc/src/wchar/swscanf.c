/* swscanf: vswscanf of its arguments (C99 §7.24.2.4). */
#include <stdarg.h>
#include <wchar.h>

int swscanf(const wchar_t *restrict s, const wchar_t *restrict format, ...)
{
    va_list ap;
    int n;

    va_start(ap, format);
    n = vswscanf(s, format, ap);
    va_end(ap);
    return n;
}
