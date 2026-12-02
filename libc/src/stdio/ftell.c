/* ftell: f's file position (C99 §7.19.9.4, docs/libc.md § Positioning) — where its fd stands, less
   the input read ahead into the buffer and not yet taken and less ungetc's byte, or plus the output
   waiting in the buffer, which a stream that appends writes at the end. Answers -1L with errno set
   when the fd cannot seek (ESPIPE on the console), or with EINVAL when ungetc at position 0 leaves
   no position. */
#include <errno.h>
#include "__port.h"
#include "__stdio.h"

long ftell(FILE *f)
{
    unsigned flags = f->flags;
    int whence = SEEK_CUR;
    long p;

    if (!(flags & __MICA_IN) && f->len && flags & __MICA_APP)
        whence = SEEK_END;
    p = _lseek(f->fd, 0L, whence);
    if (p < 0)
        return -1L;
    if (!(flags & __MICA_IN))
        return p + f->len;
    p -= f->len - f->pos;
    if (flags & __MICA_BACK)
        p--;
    if (p < 0) {
        errno = EINVAL;
        return -1L;
    }
    return p;
}
