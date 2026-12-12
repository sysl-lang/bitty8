// A `realloc` that cannot be served answers NULL with ENOMEM and leaves the block as it was: its
// contents, its place, the break. The free block it had taken in serves the next in-place growth.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    unsigned char *p = malloc(10), *q = malloc(10), *g = malloc(2);
    const char *top;
    int i;
    base = p;
    for (i = 0; i < 10; i++) p[i] = (unsigned char)(i + 1);
    free(q);
    top = _sbrk(0);
    errno = 0;
    pd(realloc(p, 0xFE00) == NULL); en(); grew(top); pm(p, 10);
    pd(realloc(p, 0xFFFD) == NULL); en(); grew(top);
    at(realloc(p, 22)); pm(p, 10);
    return g == NULL;
}
