// Growing takes the free block after it when that is enough, leaving the rest free; and a run of
// free blocks after it, freed in any order, serves as one.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    unsigned char *p = malloc(10), *q = malloc(10), *q2 = malloc(10), *g = malloc(2), *r, *m;
    const char *top = _sbrk(0);
    int i;
    base = p;
    for (i = 0; i < 10; i++) p[i] = (unsigned char)i;
    free(q);
    r = realloc(p, 16); at(r);
    m = malloc(4); at(m);
    free(q2); free(m);
    r = realloc(r, 34); at(r); pm(r, 10);
    grew(top);
    nl();
    return g == NULL;
}
