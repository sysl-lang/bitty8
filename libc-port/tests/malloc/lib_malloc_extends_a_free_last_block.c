// A free block at the end of the heap is grown by the shortfall alone, not by the whole request.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10);
    const char *top;
    base = a;
    free(a);
    top = _sbrk(0);
    at(malloc(20)); grew(top);
    nl();
    return 0;
}
