/* qsort: the nmemb elements of size bytes at base put in the order compar gives (C99 §7.20.5.2).
   It is a heapsort: at most about 2 n log2 n comparisons whatever the input, no recursion and no
   memory beyond its frame. Equal elements may end in any order, as C allows. */
#include <stdlib.h>

typedef int (*compare_fn)(const void *, const void *);

/* Exchanges the size bytes at a and at b. */
static void swap(unsigned char *a, unsigned char *b, size_t size)
{
    while (size--) {
        unsigned char t = *a;

        *a++ = *b;
        *b++ = t;
    }
}

/* Moves the element at byte offset root down the heap held in the first end bytes until neither
   child is greater. Offsets are in bytes: the children of r are at 2r + size and 2r + 2 size, and
   the first exists while r <= (end - size - 1) / 2, a test that never computes past end. */
static void sift(unsigned char *base, size_t root, size_t end, size_t size, compare_fn compar)
{
    while (end > size && root <= (end - size - 1) / 2) {
        size_t child = 2 * root + size;

        if (child + size < end && compar(base + child, base + child + size) < 0)
            child += size;
        if (compar(base + root, base + child) >= 0)
            return;
        swap(base + root, base + child, size);
        root = child;
    }
}

void qsort(void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *))
{
    unsigned char *b = base;
    size_t end = nmemb * size;
    size_t root = nmemb / 2 * size;

    while (root > 0) {
        root -= size;
        sift(b, root, end, size, compar);
    }
    while (end > size) {
        end -= size;
        swap(b, b + end, size);
        sift(b, 0, end, size, compar);
    }
}
