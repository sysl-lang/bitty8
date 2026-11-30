/* exit: flushes every open stream and closes its fd, then ends the program with status through the
   _exit stub, which does not return (C99 §7.20.4.3, docs/libc.md § Streams). An atexit handler would
   run here, before the streams are flushed. */
#include <stdlib.h>
#include <sys/b8stubs.h>
#include "__stdio.h"

void exit(int status)
{
    FILE *f;

    for (f = __b8_files; f != __b8_files + FOPEN_MAX; f++)
        if (f->flags & (__B8_R | __B8_W)) {
            __b8_flush(f);
            _close(f->fd);
        }
    _exit(status);
}
