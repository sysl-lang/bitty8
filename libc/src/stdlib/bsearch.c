/* bsearch: an element of the sorted array at base that compar finds equal to key, or NULL
   (C99 §7.20.5.1). Halves the range each step; among equal elements, which one it finds is
   unspecified. */
#include <stdlib.h>

void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *))
{
    const unsigned char *b = base;

    while (nmemb > 0) {
        size_t half = nmemb / 2;
        const unsigned char *mid = b + half * size;
        int r = compar(key, mid);

        if (r == 0)
            return (void *)mid;
        if (r > 0) {
            b = mid + size;
            nmemb -= half + 1;
        } else {
            nmemb = half;
        }
    }
    return NULL;
}
