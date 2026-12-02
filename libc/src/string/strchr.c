/* strchr: the first (char)c in s, its NUL included, or NULL (C99 §7.21.5.2). */
#include <string.h>

char *strchr(const char *s, int c)
{
    char ch = (char)c;

    for (;; s++) {
        if (*s == ch)
            return (char *)s;
        if (!*s)
            return NULL;
    }
}
