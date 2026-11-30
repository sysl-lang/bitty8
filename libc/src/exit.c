/* exit: ends the program with status through the _exit stub, which does not return (C99 §7.20.4.3,
   docs/libc.md § I/O). Every byte written has already reached fd 1, so there is nothing to flush; an
   atexit handler would run here, before _exit. */
#include <stdlib.h>
#include <sys/b8stubs.h>

void exit(int status)
{
    _exit(status);
}
