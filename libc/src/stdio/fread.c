/* fread: up to nmemb elements of size bytes read from f into ptr; answers how many whole elements were
   read, fewer than nmemb at the end of the file or on a failed read, and 0 when size or nmemb is 0
   (C99 §7.19.8.1). size × nmemb must fit the address space. */
#include "__stdio.h"

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *f)
{
    if (!size || !nmemb)
        return 0;
    return __mica_get(f, ptr, size * nmemb) / size;
}
