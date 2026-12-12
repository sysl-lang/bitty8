// `calloc` zeroes a block reused from a freed run, the header that stood inside it included.
#include "test.h"
#include "heap_prelude.h"
int main(void) {
    unsigned char *a = malloc(20), *b = malloc(20), *q;
    uint16_t s = 0, i;
    base = a;
    memset(a, 0xAB, 20); memset(b, 0xCD, 20);
    free(a); free(b);
    q = calloc(1, 42);
    for (i = 0; i < 42; i++) s += q[i];
    at(q); pu(s);
    nl();
    return 0;
}
