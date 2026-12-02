/* fopen: the file at path opened through the _open stub as mode says (C99 §7.19.5.3, docs/libc.md
   § Streams), in the first free slot of the table, with a buffer of __MICA_BUF bytes from malloc — or
   unbuffered when the heap has no room. Answers the stream, or NULL with errno set: EINVAL for a mode
   that does not start with r, w or a, EMFILE when every slot is taken, or the stub's error. */
#include <errno.h>
#include <stdlib.h>
#include "__port.h"
#include "__stdio.h"

/* The flags of r, w and a. */
static const unsigned char opens[] = { O_RDONLY, O_WRONLY | O_CREAT | O_TRUNC, O_WRONLY | O_CREAT | O_APPEND };

FILE *fopen(const char *path, const char *mode)
{
    FILE *f = __mica_files;
    int i = 0, o, fd;

    while ("rwa"[i] != *mode)
        if (++i == 3) {
            errno = EINVAL;
            return NULL;
        }
    o = opens[i];
    /* After the first letter, b changes nothing and + opens for both directions. */
    while (*++mode)
        if (*mode == '+')
            o = (o & ~3) | O_RDWR;
    while (f->flags & (__MICA_R | __MICA_W))
        if (++f == __mica_files + FOPEN_MAX) {
            errno = EMFILE;
            return NULL;
        }
    fd = _open(path, o, 0x1B6);
    if (fd < 0)
        return NULL;
    f->fd = fd;
    /* The access mode 0, 1 or 2 is R, W or both; a and a+ append. */
    f->flags = (unsigned)((o & 3) + 1);
    if (o & O_APPEND)
        f->flags |= __MICA_APP;
    f->len = 0;
    f->buf = malloc(__MICA_BUF);
    if (f->buf) {
        f->flags |= __MICA_HEAP;
        f->size = __MICA_BUF;
    } else {
        f->flags |= __MICA_NBF;
        f->buf = &f->one;
        f->size = 1;
    }
    return f;
}
