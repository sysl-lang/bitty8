/* __b8_get: up to n bytes of f into p (docs/libc.md § Buffering), ungetc's byte first, then the
   buffer, refilled with one _read of the buffer's size each time it runs dry. Once the end-of-file
   indicator is set nothing more is read until clearerr. Before stdin is refilled a line-buffered
   stdout is flushed. Answers how many bytes it stored. */
#include <sys/b8stubs.h>
#include "__stdio.h"

size_t __b8_get(FILE *f, char *p, size_t n)
{
    size_t i = 0;

    if (__b8_in(f))
        return 0;
    if (n && f->flags & __B8_BACK) {
        f->flags &= ~__B8_BACK;
        p[i++] = (char)f->back;
    }
    while (i < n) {
        if (f->pos == f->len) {
            int k;

            if (f->flags & __B8_EOF)
                break;
            if (f == stdin && stdout->flags & __B8_LBF)
                __b8_flush(stdout);
            k = _read(f->fd, f->buf, f->size);
            if (k <= 0) {
                f->flags |= k ? __B8_ERR : __B8_EOF;
                break;
            }
            f->pos = 0;
            f->len = (size_t)k;
        }
        p[i++] = (char)f->buf[f->pos++];
    }
    return i;
}
