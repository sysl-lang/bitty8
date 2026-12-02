/* vsprintf: the formatted bytes stored at s with a NUL after them; answers their number
   (C99 §7.19.6.13). The room is the rest of the address space. */
#include "__stdio.h"

int vsprintf(char *s, const char *format, __mica_va_list arg)
{
    struct __sink k;

    k.at = s;
    k.room = 0xFFFFu - (size_t)s;
    k.file = 0;
    k.count = 0;
    __format(&k, format, arg);
    *k.at = '\0';
    return k.count;
}
