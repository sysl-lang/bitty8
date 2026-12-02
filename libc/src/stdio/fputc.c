/* fputc: the byte (unsigned char)c put on f; answers that byte, or EOF when it cannot be written
   (C99 §7.19.7.3). */
#include "__stdio.h"

int fputc(int c, FILE *f)
{
    unsigned char b = (unsigned char)c;

    return __mica_put(f, (const char *)&b, 1) ? b : EOF;
}
