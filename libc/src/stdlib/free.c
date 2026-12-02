/* free: the block of p marked free, or nothing when p is NULL (C99 §7.20.3.2). Adjacent free blocks
   become one when malloc or realloc next walks over them (docs/libc.md § Memory allocation). */
#include <stdlib.h>
#include "__heap.h"

void free(void *p)
{
    if (p)
        ((size_t *)p)[-1] &= ~__MICA_USED;
}
