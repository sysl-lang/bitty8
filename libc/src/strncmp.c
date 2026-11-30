/* strncmp: at most n bytes of a and b compared as unsigned char, stopping at a NUL
   (C99 §7.21.4.4). */
#include <string.h>

int strncmp(const char *a, const char *b, size_t n)
{
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;

    for (; n; n--, x++, y++)
        if (*x != *y || !*x)
            return *x - *y;
    return 0;
}
