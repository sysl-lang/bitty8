// Shrinking stays in place and frees the rest, which the next request of its size takes; a size in
// the same even block cuts nothing off.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    unsigned char *p = malloc(20), *g = malloc(2), *r;
    const char *top = _sbrk(0);
    int i;
    base = p;
    for (i = 0; i < 20; i++) p[i] = (unsigned char)i;
    at(realloc(p, 19));
    r = realloc(p, 8); at(r); pm(r, 8);
    at(malloc(10)); grew(top);
    nl();
    return g == NULL;
}
