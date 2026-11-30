/* The heap malloc, free, calloc and realloc share (docs/libc.md § Memory allocation): a run of
   blocks from the first malloc's break to __b8_heap_end, each a size_t header and its payload. A
   header holds the block's whole size in bytes, itself included, which is always even, and bit 0
   set when the block is in use. */
#ifndef __B8_HEAP_INTERNAL_H
#define __B8_HEAP_INTERNAL_H

#include <stddef.h>

#define __B8_USED 1u

/* The largest request: its block, a header and the payload rounded up to even, is 0xFFFE bytes. */
#define __B8_MOST 0xFFFCu

/* The block after the one whose header is at h. */
#define __B8_NEXT(h) ((size_t *)((char *)(h) + (*(h) & ~__B8_USED)))

/* The end of the last block, which is the break as malloc last moved it; null before the first
   malloc. */
extern size_t *__b8_heap_end;

/* The block at h grown over every free block that follows it; its in-use bit is kept. */
void __b8_absorb(size_t *h);

/* The block at h, at least need bytes, cut to need bytes with the rest a free block of its own
   when there is any, and marked in use. */
void __b8_take(size_t *h, size_t need);

#endif
