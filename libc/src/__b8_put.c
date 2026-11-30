/* __b8_put: the n bytes at p put on f (docs/libc.md § Buffering). A stream that was reading drops
   its unread input and turns to writing; stdout's first write decides its buffering. Each byte goes
   into the buffer, which is flushed when it is full — at once for an unbuffered stream, whose buffer
   is one byte — or, line-buffered, after a newline. Answers how many bytes it took: n, or the bytes
   before the one whose flush failed, or 0 with EBADF when f is not open for writing. */
#include <errno.h>
#include <sys/b8stubs.h>
#include "__stdio.h"

size_t __b8_put(FILE *f, const char *p, size_t n)
{
    unsigned flags = f->flags;
    size_t i = 0;

    if (!(flags & __B8_W)) {
        f->flags = flags | __B8_ERR;
        errno = EBADF;
        return 0;
    }
    if (flags & __B8_IN) {
        flags &= ~(__B8_IN | __B8_BACK);
        f->len = 0;
    }
    if (flags & __B8_PROBE) {
        /* _isatty sets errno for a descriptor that is not a terminal; the write leaves it alone. */
        int e = errno;

        flags &= ~__B8_PROBE;
        if (_isatty(f->fd))
            flags |= __B8_LBF;
        errno = e;
    }
    f->flags = flags;
    while (i < n) {
        char c = p[i++];

        f->buf[f->len++] = (unsigned char)c;
        if ((f->len == f->size || (c == '\n' && flags & __B8_LBF)) && __b8_flush(f))
            return i - 1;
    }
    return n;
}
