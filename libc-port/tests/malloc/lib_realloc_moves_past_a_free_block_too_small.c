// With a free block after it that is not enough, growing moves too, and the free space it had taken
// in goes back with the old block: a request as big as both is served from it.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    unsigned char *p = malloc(10), *q = malloc(4), *g = malloc(2), *r;
    int i;
    base = p;
    for (i = 0; i < 10; i++) p[i] = (unsigned char)(i + 1);
    free(q);
    r = realloc(p, 20); at(r); pm(r, 10);
    at(malloc(16));
    nl();
    return g == NULL;
}
