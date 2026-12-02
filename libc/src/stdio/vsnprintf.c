/* vsnprintf: at most n - 1 formatted bytes stored at s and a NUL after them when n > 0; answers the
   length the whole output would have had (C99 §7.19.6.12). */
#include "__stdio.h"

int vsnprintf(char *s, size_t n, const char *format, __mica_va_list arg)
{
    struct __sink k;

    k.at = s;
    k.room = n ? n - 1 : 0;
    k.file = 0;
    k.count = 0;
    __format(&k, format, arg);
    if (n)
        *k.at = '\0';
    return k.count;
}
