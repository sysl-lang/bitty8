/* strcpy: src and its NUL copied to dst (C99 §7.21.2.3). */
#include <string.h>

char *strcpy(char *restrict dst, const char *restrict src)
{
    char *d = dst;

    while ((*d++ = *src++) != '\0')
        ;
    return dst;
}
