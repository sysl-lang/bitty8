/* getc: fgetc, a function rather than a macro (C99 §7.19.7.5). */
#include <stdio.h>

int getc(FILE *f)
{
    return fgetc(f);
}
