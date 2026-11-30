/* __b8_flush: the output waiting in f's buffer written to its fd through the _write stub, again after
   a short count; answers 0, or EOF when a write fails, with the error indicator set and the waiting
   bytes dropped. A stream that is reading has nothing to write. */
#include <sys/b8stubs.h>
#include "__stdio.h"

int __b8_flush(FILE *f)
{
    unsigned char *p = f->buf;

    if (f->flags & __B8_IN)
        return 0;
    while (f->len) {
        int k = _write(f->fd, p, f->len);

        if (k <= 0) {
            f->flags |= __B8_ERR;
            f->len = 0;
            return EOF;
        }
        p += k;
        f->len -= (size_t)k;
    }
    return 0;
}
