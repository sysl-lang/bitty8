// `realloc(p, 0)` answers `p` itself with no room left in it, and frees the rest; `p` is still a
// block that `free` takes back.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *p = malloc(20), *g = malloc(2), *r, *m;
    const char *top = _sbrk(0);
    base = p;
    r = realloc(p, 0); at(r);
    m = malloc(18); at(m);
    free(r); free(m);
    at(malloc(20)); grew(top);
    nl();
    return g == NULL;
}
