/* vprintf: the formatted bytes written to the console in chunks of __SINK_BUFFER, one TRAP each;
   answers their number (C99 §7.19.6.10). */
#include "__stdio.h"

int vprintf(const char *format, __b8_va_list arg)
{
    char buf[__SINK_BUFFER];
    struct __sink k;

    k.at = buf;
    k.room = __SINK_BUFFER;
    k.start = buf;
    k.count = 0;
    __format(&k, format, arg);
    if (k.at != buf)
        __write(buf, (size_t)(k.at - buf));
    return k.count;
}
