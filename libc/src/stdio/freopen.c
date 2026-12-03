/* freopen: f closed — any failure ignored, its indicators cleared, a temporary file removed — and the
   file at path opened in its place as fopen opens it, so the same FILE pointer now reads or writes
   that file (C99 §7.19.5.4, docs/libc.md § Streams). Answers f, or a null pointer with fopen's errno
   and f closed. A null path, which C99 makes a change of f's mode, is refused: no change of mode is
   provided, and f is answered as a null pointer with EINVAL and left as it was. */
#include <errno.h>
#include "__stdio.h"

FILE *freopen(const char *path, const char *mode, FILE *f)
{
    FILE *g;

    if (!path) {
        errno = EINVAL;
        return NULL;
    }
    if (f->flags & (__MICA_R | __MICA_W))
        fclose(f);
    g = fopen(path, mode);
    if (!g)
        return NULL;
    /* fopen took the first free slot, which is f's unless one before it was free too. */
    if (g != f) {
        *f = *g;
        if (f->buf == &g->one)
            f->buf = &f->one;
        g->flags = 0;
    }
    return f;
}
