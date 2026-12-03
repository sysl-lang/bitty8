/* wcstok: the next token of s1, or with s1 null of the wide string *ptr holds the rest of: delimiters
   of s2 are skipped, the token runs to the next delimiter, which is written over with a null wide
   character and past which *ptr is left, or to the string's end, after which every call gives a null
   pointer until a new string (C99 §7.24.4.5.7). The caller keeps the place in *ptr, so two strings may
   be split at once. */
#include <wchar.h>

wchar_t *wcstok(wchar_t *restrict s1, const wchar_t *restrict s2, wchar_t **restrict ptr)
{
    wchar_t *s = s1 ? s1 : *ptr;

    if (!s)
        return NULL;
    s += wcsspn(s, s2);
    if (!*s) {
        *ptr = NULL;
        return NULL;
    }
    *ptr = s + wcscspn(s, s2);
    if (**ptr)
        *(*ptr)++ = 0;
    else
        *ptr = NULL;
    return s;
}
