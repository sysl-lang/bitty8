// A request too big for the heap answers NULL with ENOMEM and leaves the break: one whose block would
// pass 0xFFFF (0xFFFF, 0xFFFD), one at the largest block (0xFFFC), and one over 0x7FFF bytes, which
// `_sbrk` is asked for in two steps and the first undone. One over 0x7FFF that fits is granted, the
// free 2-byte block `malloc(0)` left at the end of the heap counted in. The heap is started first,
// so that evening an odd `__heap_start` is not counted as a move.
#include "test.h"
#include "heap_prelude.h"
static void refused(size_t n) { const char *top = _sbrk(0); errno = 0; pd(malloc(n) == NULL); en(); grew(top); }
int main(void) {
    const char *top;
    char *q;
    free(malloc(0));
    refused(0xFFFF); refused(0xFFFD); refused(0xFFFC); refused(0xFE00);
    nl();
    top = _sbrk(0);
    q = malloc(0x9000);
    pd(q != NULL); q[0] = 1; q[0x8FFF] = 2; grew(top);
    free(q);
    refused(0xFFFC);
    nl();
    return 0;
}
