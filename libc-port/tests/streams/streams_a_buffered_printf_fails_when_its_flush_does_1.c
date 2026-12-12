// Buffered, a `printf` that fits the buffer answers its count, and one that fills it answers EOF when
// the flush fails, as does `fflush`; line-buffered, a newline flushes, so `printf` of a line answers
// EOF. `fprintf` on a stream open only for reading answers EOF with EBADF.
#include "test.h"
#include "files_prelude.h"
#include <sys/b8stubs.h>
int main(void) {
    int r1, r2, r3;
    _close(1);
    r1 = printf("x"); r2 = printf("%200s", ""); r3 = fflush(stdout);
    fprintf(stderr, "%d %d %d", r1, r2, r3);
    return 0;
}
