/* exit: calls the functions atexit registered, the last first, then flushes every open stream and
   closes its fd, removing a temporary file, then ends the program with status through the _exit
   stub, which does not return (C99 §7.20.4.3, §7.19.4.3, docs/libc.md § Streams). __mica_exit_hook is
   null until atexit registers one; __mica_close_hook, which fclose calls as well, is set by the first
   tmpfile, which alone marks a stream __MICA_TMP. */
#include <stdlib.h>
#include "__port.h"
#include "__stdio.h"

void (*__mica_exit_hook)(void);
void (*__mica_close_hook)(FILE *);

void exit(int status)
{
    FILE *f;

    if (__mica_exit_hook)
        __mica_exit_hook();
    for (f = __mica_files; f != __mica_files + FOPEN_MAX; f++)
        if (f->flags & (__MICA_R | __MICA_W)) {
            __mica_flush(f);
            _close(f->fd);
            if (f->flags & __MICA_TMP)
                __mica_close_hook(f);
        }
    _exit(status);
}
