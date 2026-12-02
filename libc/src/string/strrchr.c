/* strrchr: the last (char)c in s, its NUL included, or NULL (C99 §7.21.5.5). */
#include <string.h>

char *strrchr(const char *s, int c)
{
    char ch = (char)c;
    const char *last = NULL;

    for (;; s++) {
        if (*s == ch)
            last = s;
        if (!*s)
            return (char *)last;
    }
}
