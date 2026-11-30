/* strncpy: at most n bytes of src to dst, and NULs after a shorter src up to n (C99 §7.21.2.4).
   A src of n bytes or more leaves dst unterminated. */
#include <string.h>

char *strncpy(char *restrict dst, const char *restrict src, size_t n)
{
    char *d = dst;

    for (; n && *src; n--)
        *d++ = *src++;
    for (; n; n--)
        *d++ = '\0';
    return dst;
}
