/* putc: fputc, a function rather than a macro (C99 §7.19.7.8). */
#include <stdio.h>

int putc(int c, FILE *f)
{
    return fputc(c, f);
}
