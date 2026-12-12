// `realloc(NULL, n)` takes what `malloc(n)` would, `realloc(NULL, 0)` included.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *p = realloc(NULL, 10);
    base = p;
    at(p);
    free(p);
    at(malloc(10)); at(realloc(NULL, 0));
    nl();
    return 0;
}
