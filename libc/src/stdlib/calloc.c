/* calloc: room for nmemb objects of size bytes, zeroed; NULL with errno ENOMEM when nmemb * size
   passes size_t or malloc cannot find the room (C99 §7.20.3.1). */
#include <stdlib.h>
#include <string.h>
#include <errno.h>

void *calloc(size_t nmemb, size_t size)
{
    void *p;

    if (size && nmemb > (size_t)-1 / size) {
        errno = ENOMEM;
        return NULL;
    }
    p = malloc(nmemb * size);
    if (p)
        memset(p, 0, nmemb * size);
    return p;
}
