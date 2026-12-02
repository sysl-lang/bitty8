/* fwrite: nmemb elements of size bytes from ptr put on f; answers how many whole elements were taken,
   fewer than nmemb only when a write fails, and 0 when size or nmemb is 0 (C99 §7.19.8.2). size × nmemb
   must fit the address space. */
#include "__stdio.h"

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *f)
{
    if (!size || !nmemb)
        return 0;
    return __mica_put(f, ptr, size * nmemb) / size;
}
