/* strcmp: a and b compared as unsigned char up to the first difference or NUL (C99 §7.21.4.2). */
#include <string.h>

int strcmp(const char *a, const char *b)
{
    const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;

    while (*x && *x == *y) {
        x++;
        y++;
    }
    return *x - *y;
}
