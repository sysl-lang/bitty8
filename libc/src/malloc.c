/* malloc: room for n bytes, first fit among the heap's free blocks, the heap grown through the _sbrk
   stub when none fits; NULL with errno ENOMEM when the break cannot move (C99 §7.20.3.3,
   docs/libc.md § Memory allocation). malloc(0) answers a block with no room, a pointer of its own. */
#include <stdlib.h>
#include <errno.h>
#include <sys/b8stubs.h>
#include "__heap.h"

size_t *__b8_heap_end;

/* The first block's header. */
static size_t *heap_start;

void __b8_absorb(size_t *h)
{
    size_t *n;

    while ((n = __B8_NEXT(h)) != __b8_heap_end && !(*n & __B8_USED))
        *h += *n;
}

void __b8_take(size_t *h, size_t need)
{
    size_t rest = (*h & ~__B8_USED) - need;

    if (rest) {
        *(size_t *)((char *)h + need) = rest;
        *h = need;
    }
    *h |= __B8_USED;
}

/* The break moved up by incr bytes, all of it or none. _sbrk takes an int, so a move past 0x7FFF
   is two, the first undone when the second is refused. */
static int grow(size_t incr)
{
    if (incr > 0x7FFF) {
        if (_sbrk(0x7FFF) == (void *)-1)
            return 0;
        incr -= 0x7FFF;
        if (_sbrk((int)incr) == (void *)-1) {
            _sbrk(-0x7FFF);
            return 0;
        }
        return 1;
    }
    return _sbrk((int)incr) != (void *)-1;
}

void *malloc(size_t n)
{
    size_t need, *h, *top = NULL;

    if (n > __B8_MOST) {
        errno = ENOMEM;
        return NULL;
    }
    need = (n + 3) & ~1u;

    if (!__b8_heap_end) {
        char *b = _sbrk(0);

        if ((size_t)b & 1) {
            if (_sbrk(1) == (void *)-1)
                return NULL;
            b++;
        }
        heap_start = __b8_heap_end = (size_t *)b;
    }

    /* After the walk, top is the last block when it is free: it has absorbed every free block
       after it, so it ends at the break. */
    for (h = heap_start; h != __b8_heap_end; h = __B8_NEXT(h)) {
        top = NULL;
        if (!(*h & __B8_USED)) {
            __b8_absorb(h);
            if (*h >= need) {
                __b8_take(h, need);
                return h + 1;
            }
            top = h;
        }
    }

    if (!top)
        top = __b8_heap_end;
    if (!grow(need - (top == __b8_heap_end ? 0 : *top)))
        return NULL;
    *top = need | __B8_USED;
    __b8_heap_end = (size_t *)((char *)top + need);
    return top + 1;
}
