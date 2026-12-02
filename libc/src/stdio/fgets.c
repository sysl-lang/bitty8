/* fgets: bytes of f into s up to and including a newline, at most n - 1 of them, and a NUL after
   (C99 §7.19.7.2). Answers s, or NULL — with s untouched — when the file ends before a byte is read, or
   when a read fails, or when n is not positive. With n of 1 it reads nothing and stores the NUL. */
#include "__stdio.h"

char *fgets(char *s, int n, FILE *f)
{
    char *p = s;

    if (n <= 0)
        return NULL;
    while (--n) {
        if (!__mica_get(f, p, 1)) {
            if (p == s || f->flags & __MICA_ERR)
                return NULL;
            break;
        }
        if (*p++ == '\n')
            break;
    }
    *p = '\0';
    return s;
}
