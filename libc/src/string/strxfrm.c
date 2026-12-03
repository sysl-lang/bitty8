/* strxfrm: src transformed so that strcmp of two transforms orders them as strcoll orders the
   originals, written into dst with its null character when it fits in n bytes, and its length
   answered either way (C99 §7.21.4.5). In the "C" locale the transform is src itself; when the length
   is n or more nothing is written, so dst may be NULL with n 0. Derived from PDCLib's
   functions/string/strxfrm.c (PDCLib, the Public Domain C Library, by Martin Baute and contributors,
   CC0 1.0, https://github.com/DevSolar/pdclib at commit 38b588d2f97ca5346ebebfd01f05f318ef116692). */
#include <string.h>

size_t strxfrm(char *restrict dst, const char *restrict src, size_t n)
{
    size_t len = strlen(src);

    if (len < n)
        while ((*dst++ = *src++))
            ;
    return len;
}
