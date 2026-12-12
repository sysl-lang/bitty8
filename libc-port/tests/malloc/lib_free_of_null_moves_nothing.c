// `free(NULL)` moves nothing: not the break, not a block.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    const char *top = _sbrk(0);
    char *p;
    free(NULL);
    grew(top);
    p = malloc(4); base = p;
    free(NULL);
    at(malloc(4));
    nl();
    return 0;
}
