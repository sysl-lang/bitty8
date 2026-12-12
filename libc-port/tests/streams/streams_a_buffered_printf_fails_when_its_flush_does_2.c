// Buffered, a `printf` that fits the buffer answers its count, and one that fills it answers EOF when
// the flush fails, as does `fflush`; line-buffered, a newline flushes, so `printf` of a line answers
// EOF. `fprintf` on a stream open only for reading answers EOF with EBADF.
#include "test.h"
#include "files_prelude.h"
#include <sys/b8stubs.h>
int main(void) {
    int r1, r2;
    printf("");
    _close(1);
    r1 = printf("y"); r2 = printf("x\n");
    fprintf(stderr, "%d %d ", r1, r2);
    errno = 0;
    r1 = fprintf(fopen("f", "r"), "z");
    fprintf(stderr, "%d %d", r1, errno == EBADF);
    return 0;
}
