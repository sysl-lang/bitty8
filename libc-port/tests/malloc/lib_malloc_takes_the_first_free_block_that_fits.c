// First fit: of two free blocks the first that is big enough serves, even when a later one fits
// exactly, and the rest of it serves next.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10), *g1 = malloc(2), *b = malloc(4), *g2 = malloc(2);
    const char *top = _sbrk(0);
    base = a;
    at(b); at(g2);
    free(a); free(b);
    at(malloc(4)); at(malloc(4)); at(malloc(4));
    grew(top);
    nl();
    return g1 == g2;
}
