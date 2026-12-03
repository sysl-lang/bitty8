/* gets: bytes of stdin into s up to a newline, which is read and dropped, or the end of the file, and
   a NUL after them (C99 §7.19.7.7). Answers s, or NULL — with s untouched — when the file ends before a
   byte is read, or when a read fails. It cannot know s's size: fgets is the safe form. */
#include "__stdio.h"

char *gets(char *s)
{
    char *p = s;

    for (;;) {
        if (!__mica_get(stdin, p, 1)) {
            if (p == s || stdin->flags & __MICA_ERR)
                return NULL;
            break;
        }
        if (*p == '\n')
            break;
        p++;
    }
    *p = '\0';
    return s;
}
