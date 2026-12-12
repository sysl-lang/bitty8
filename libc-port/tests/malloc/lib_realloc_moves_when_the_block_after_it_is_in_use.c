// With the block after it in use, growing moves: the contents are copied and the old block freed,
// so the next request of its size takes it.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    unsigned char *p = malloc(10), *q = malloc(10), *r;
    int i;
    base = p;
    for (i = 0; i < 10; i++) p[i] = (unsigned char)(i + 1);
    r = realloc(p, 30); at(r); pm(r, 10);
    at(malloc(10));
    nl();
    return q == NULL;
}
