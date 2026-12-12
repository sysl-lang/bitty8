// A freed block is reused, whole or cut, without moving the break.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    char *a = malloc(10), *b = malloc(10);
    const char *top = _sbrk(0);
    char *c;
    base = a;
    at(b);
    free(a);
    c = malloc(10); at(c);
    free(c);
    at(malloc(4)); at(malloc(4));
    grew(top);
    nl();
    return 0;
}
