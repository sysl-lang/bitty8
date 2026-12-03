/* wcsxfrm: s2 transformed so that wcscmp of two transforms orders them as wcscoll orders the
   originals, written into s1 with its null wide character when it fits in n, and its length answered
   either way (C99 §7.24.4.4.4). In the "C" locale the transform is s2 itself; when the length is n or
   more nothing is written, so s1 may be a null pointer with n 0. */
#include <wchar.h>

size_t wcsxfrm(wchar_t *restrict s1, const wchar_t *restrict s2, size_t n)
{
    size_t len = wcslen(s2);

    if (len < n)
        wmemcpy(s1, s2, len + 1);
    return len;
}
