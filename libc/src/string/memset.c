/* memset: n bytes of dst set to (unsigned char)c (C99 §7.21.6.1). */
#include <string.h>

void *memset(void *dst, int c, size_t n)
{
    unsigned char *d = dst;

    while (n--)
        *d++ = (unsigned char)c;
    return dst;
}
