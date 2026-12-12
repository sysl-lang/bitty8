// Backward: `a` freed, then `b` after it; the same.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10), *b = malloc(10), *c = malloc(10);
    const char *top = _sbrk(0);
    base = a;
    free(a); free(b);
    at(malloc(22)); grew(top);
    nl();
    return c == NULL;
}
