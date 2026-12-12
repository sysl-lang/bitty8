// Three blocks become one when the middle one is freed last; before that, the two free ones on
// either side of it serve no request bigger than each.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10), *b = malloc(10), *c = malloc(10), *g = malloc(10), *x;
    const char *top = _sbrk(0);
    base = a;
    free(a); free(c);
    x = malloc(22); at(x); grew(top);
    free(b);
    at(malloc(34)); grew(top);
    nl();
    return x == g;
}
