/* strtok: the next token of s, or with s NULL of the string the last call left off in: delimiters
   are skipped, the token runs to the next delimiter, which is written over with a null character and
   where the next call starts, or to the string's end, after which every call gives NULL until a new
   string (C99 §7.21.5.8). A first call with s NULL gives NULL. */
#include <string.h>

char *strtok(char *restrict s, const char *restrict delim)
{
    static char *next;

    if (!s && !(s = next))
        return NULL;
    s += strspn(s, delim);
    if (!*s) {
        next = NULL;
        return NULL;
    }
    next = s + strcspn(s, delim);
    if (*next)
        *next++ = '\0';
    else
        next = NULL;
    return s;
}
