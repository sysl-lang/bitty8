/* __mica_get: up to n bytes of f into p (docs/libc.md § Buffering), ungetc's byte first, then the
   buffer, refilled with one _read of the buffer's size each time it runs dry. Once the end-of-file
   indicator is set nothing more is read until clearerr. Before stdin is refilled a line-buffered
   stdout is flushed. Answers how many bytes it stored. */
#include "__port.h"
#include "__stdio.h"

size_t __mica_get(FILE *f, char *p, size_t n)
{
    size_t i = 0;

    if (__mica_in(f))
        return 0;
    if (n && f->flags & __MICA_BACK) {
        f->flags &= ~__MICA_BACK;
        p[i++] = (char)f->back;
    }
    while (i < n) {
        if (f->pos == f->len) {
            int k;

            if (f->flags & __MICA_EOF)
                break;
            if (f == stdin && stdout->flags & __MICA_LBF)
                __mica_flush(stdout);
            k = _read(f->fd, f->buf, f->size);
            if (k <= 0) {
                f->flags |= k ? __MICA_ERR : __MICA_EOF;
                break;
            }
            f->pos = 0;
            f->len = (size_t)k;
        }
        p[i++] = (char)f->buf[f->pos++];
    }
    return i;
}
