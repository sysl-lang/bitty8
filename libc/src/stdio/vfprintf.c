/* vfprintf: the formatted bytes put on f in chunks of __SINK_BUFFER (C99 §7.19.6.8); answers their
   number, or EOF when one of them could not be written. The error indicator is cleared while the
   output is formed, so only this call's failure is seen, and restored afterwards. */
#include "__stdio.h"

int vfprintf(FILE *f, const char *format, __mica_va_list arg)
{
    char buf[__SINK_BUFFER];
    struct __sink k;
    unsigned err = f->flags & __MICA_ERR;

    f->flags &= ~__MICA_ERR;
    k.at = buf;
    k.room = __SINK_BUFFER;
    k.file = f;
    k.count = 0;
    __format(&k, format, arg);
    __mica_put(f, buf, __SINK_BUFFER - k.room);
    if (f->flags & __MICA_ERR)
        return EOF;
    f->flags |= err;
    return k.count;
}
