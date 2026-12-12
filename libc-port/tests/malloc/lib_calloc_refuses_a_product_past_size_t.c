// A product `nmemb * size` past 0xFFFF answers NULL with ENOMEM, whether it wraps to 0 (256 × 256)
// or to a small size (257 × 256 is 256 after the wrap) — the cases a missed check would grant. A
// product that fits but is too big for the heap is refused by `malloc` the same way; a zero in
// either place is `malloc(0)`.
#include "test.h"
#include "heap_prelude.h"
static void over(size_t m, size_t s) { const char *top = _sbrk(0); errno = 0; pd(calloc(m, s) == NULL); en(); grew(top); }
int main(void) {
    over(256, 256); over(257, 256); over(2, 0x8000); over(0x8000, 2); over(0xFFFF, 0xFFFF);
    nl();
    over(255, 257);
    pd(calloc(0, 0xFFFF) != NULL); pd(calloc(0xFFFF, 0) != NULL); pd(errno == 0);
    nl();
    return 0;
}
