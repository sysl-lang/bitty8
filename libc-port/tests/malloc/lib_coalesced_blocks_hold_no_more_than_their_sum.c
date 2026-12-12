// A run of two free blocks holds 22 bytes of payload and not 23: the 23 grow the heap by their 26,
// and the run still serves 22 afterwards.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10), *b = malloc(10), *c = malloc(10);
    const char *top = _sbrk(0);
    base = a;
    free(b); free(a);
    at(malloc(23)); grew(top);
    at(malloc(22));
    nl();
    return c == NULL;
}
