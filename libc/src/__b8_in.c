/* __b8_in: f turned to reading (docs/libc.md § Buffering): a stream that was writing flushes its
   output first and starts with an empty buffer. Answers 0, or EOF when the flush fails or f is not
   open for reading, which sets the error indicator and EBADF. */
#include <errno.h>
#include "__stdio.h"

int __b8_in(FILE *f)
{
    if (!(f->flags & __B8_R)) {
        f->flags |= __B8_ERR;
        errno = EBADF;
        return EOF;
    }
    if (!(f->flags & __B8_IN)) {
        if (__b8_flush(f))
            return EOF;
        f->flags |= __B8_IN;
        f->pos = 0;
    }
    return 0;
}
