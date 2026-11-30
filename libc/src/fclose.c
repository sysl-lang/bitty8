/* fclose: f's output flushed, its fd closed through the _close stub, a buffer from malloc freed and
   its slot free again; answers 0, or EOF when the flush or the close fails (C99 §7.19.5.1). */
#include <stdlib.h>
#include <sys/b8stubs.h>
#include "__stdio.h"

int fclose(FILE *f)
{
    int r = __b8_flush(f);

    if (_close(f->fd))
        r = EOF;
    if (f->flags & __B8_HEAP)
        free(f->buf);
    f->flags = 0;
    return r;
}
