/* _Exit: ends the program with status through the _exit stub, calling no atexit function and flushing
   no stream, so whatever waits in a buffer is lost (C99 §7.20.4.4, which leaves the flushing to the
   implementation). */
#include <stdlib.h>
#include "__port.h"

void _Exit(int status)
{
    _exit(status);
}
