/* memmove: n bytes from src to dst, which may overlap (C99 §7.21.2.2). Copies forward when dst
   is below src and backward otherwise, so no byte is read after it is written. */
#include <string.h>

void *memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;

    if (d < s) {
        while (n--)
            *d++ = *s++;
    } else {
        d += n;
        s += n;
        while (n--)
            *--d = *--s;
    }
    return dst;
}
