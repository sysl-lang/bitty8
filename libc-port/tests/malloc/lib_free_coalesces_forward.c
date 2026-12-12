// Forward: `b` freed, then `a` before it; the two serve one request as big as both, from `a`, with
// the break where it was. A request one byte too big grows the heap instead, and leaves the run.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10), *b = malloc(10), *c = malloc(10);
    const char *top = _sbrk(0);
    base = a;
    free(b); free(a);
    at(malloc(22)); grew(top);
    at(malloc(1)); grew(top);
    nl();
    return c == NULL;
}
