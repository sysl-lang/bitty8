// Allocating until the break meets the stack's margin answers NULL with ENOMEM and moves nothing,
// and keeps answering so; a block freed then serves the same request again, and once every block
// is freed their run serves one request as big as all of them.
#include "test.h"
#include "heap_prelude.h"
static char *p[80];
int main(void) {
    const char *top;
    int n = 0, i;
    while ((p[n] = malloc(1000)) != NULL) n++;
    pd(n > 20); en();
    top = _sbrk(0);
    pd(malloc(1000) == NULL); en(); grew(top);
    free(p[3]);
    pd(malloc(1000) == p[3]); pd(errno == 0);
    pd(malloc(1000) == NULL); en(); grew(top);
    for (i = 0; i < n; i++) free(p[i]);
    pd(malloc((size_t)n * 1002 - 2) == p[0]); grew(top);
    nl();
    return 0;
}
