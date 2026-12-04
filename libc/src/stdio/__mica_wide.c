/* __mica_wide: the start of a wide operation on f (C99 §7.19.2p4, docs/libc.md § Streams). A
   byte-oriented stream refuses it: the error indicator and EBADF are set and EOF answered. Any other
   answers 0, with its conversion state made initial if it was not yet wide-oriented and WIDE cleared
   while the operation runs, so that the byte cores, which refuse a wide-oriented stream, serve it;
   __MICA_WIDE_END then makes it wide-oriented. */
#include <errno.h>
#include "__stdio.h"

int __mica_wide(FILE *f)
{
    unsigned flags = f->flags;

    if ((flags & (__MICA_BYTE | __MICA_WIDE)) == __MICA_BYTE) {
        f->flags = flags | __MICA_ERR;
        errno = EBADF;
        return EOF;
    }
    if (!(flags & __MICA_WIDE))
        f->state.__need = 0;
    f->flags = flags & ~__MICA_WIDE;
    return 0;
}
