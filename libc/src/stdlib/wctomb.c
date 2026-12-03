/* wctomb: wc written into s as the "C" locale's UTF-8, answering its bytes, or -1 for a surrogate,
   which is no character (C99 §7.20.7.3); a null s answers 0, the encoding having no shift states. */
#include <stdlib.h>
#include <wchar.h>

int wctomb(char *s, wchar_t wc)
{
    if (!s)
        return 0;
    return (int)wcrtomb(s, wc, NULL);
}
