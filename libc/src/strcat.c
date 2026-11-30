/* strcat: src and its NUL appended over dst's NUL (C99 §7.21.3.1). */
#include <string.h>

char *strcat(char *restrict dst, const char *restrict src)
{
    char *d = dst;

    while (*d)
        d++;
    while ((*d++ = *src++) != '\0')
        ;
    return dst;
}
