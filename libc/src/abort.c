/* abort: ends the program abnormally through the _abort stub, which does not return; no atexit
   handler runs and no stream is flushed (C99 §7.20.4.1, docs/libc.md § Streams). */
#include <stdlib.h>
#include <sys/b8stubs.h>

void abort(void)
{
    _abort();
}
