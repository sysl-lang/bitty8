/* strstr: the first place needle occurs in haystack, or NULL; an empty needle is found at the
   start (C99 §7.21.5.7). */
#include <string.h>

char *strstr(const char *haystack, const char *needle)
{
    for (;; haystack++) {
        const char *h = haystack, *n = needle;

        while (*n && *h == *n) {
            h++;
            n++;
        }
        if (!*n)
            return (char *)haystack;
        if (!*haystack)
            return NULL;
    }
}
