/* strlen: the number of bytes before the terminating NUL (C99 §7.21.6.3). */
#include <string.h>

size_t strlen(const char *s)
{
    const char *p = s;

    while (*p)
        p++;
    return (size_t)(p - s);
}
