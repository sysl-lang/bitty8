/* __mica_in: f turned to reading (docs/libc.md § Buffering): a stream that was writing flushes its
   output first and starts with an empty buffer. Answers 0, or EOF when the flush fails, or when f is
   not open for reading or is wide-oriented, which sets the error indicator and EBADF. A stream turned
   to reading is byte-oriented from here on (docs/libc.md § Streams): one that was already reading is,
   unless a wide operation, which turns it to wide, is reading it. */
#include <errno.h>
#include "__stdio.h"

int __mica_in(FILE *f)
{
    if ((f->flags & (__MICA_R | __MICA_WIDE)) != __MICA_R) {
        f->flags |= __MICA_ERR;
        errno = EBADF;
        return EOF;
    }
    if (!(f->flags & __MICA_IN)) {
        if (__mica_flush(f))
            return EOF;
        f->flags |= __MICA_IN | __MICA_BYTE;
        f->pos = 0;
    }
    return 0;
}
