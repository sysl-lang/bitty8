// `malloc(0)` takes a 2-byte block, the header alone; a freed one serves the next `malloc(0)`.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    void *p = malloc(0), *q = malloc(0);
    base = p;
    at(q);
    free(p);
    at(malloc(0));
    nl();
    return 0;
}
