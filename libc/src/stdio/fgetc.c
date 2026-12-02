/* fgetc: the next byte of f as an unsigned char, or EOF at the end of the file or when the read
   fails (C99 §7.19.7.1). */
#include "__stdio.h"

int fgetc(FILE *f)
{
    unsigned char c;

    return __mica_get(f, (char *)&c, 1) ? c : EOF;
}
