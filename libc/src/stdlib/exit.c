/* exit: calls the functions atexit registered, the last first, then flushes every open stream and
   closes its fd, then ends the program with status through the _exit stub, which does not return
   (C99 §7.20.4.3, docs/libc.md § Streams). __mica_exit_hook is null until atexit registers one. */
#include <stdlib.h>
#include "__port.h"
#include "__stdio.h"

void (*__mica_exit_hook)(void);

void exit(int status)
{
    FILE *f;

    if (__mica_exit_hook)
        __mica_exit_hook();
    for (f = __mica_files; f != __mica_files + FOPEN_MAX; f++)
        if (f->flags & (__MICA_R | __MICA_W)) {
            __mica_flush(f);
            _close(f->fd);
        }
    _exit(status);
}
