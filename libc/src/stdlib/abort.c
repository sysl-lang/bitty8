/* abort: raises SIGABRT, whose default action ends the program abnormally through the _abort stub;
   should a handler return, or the signal be ignored, the program ends through _abort all the same, so
   only a handler that does not return (longjmp, exit) keeps it going (C99 §7.20.4.1). No atexit
   function runs and no stream is flushed (docs/libc.md § Streams, § Signals). */
#include <stdlib.h>
#include <signal.h>
#include "__port.h"

void abort(void)
{
    raise(SIGABRT);
    _abort();
}
