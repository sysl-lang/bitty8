/* getchar: fgetc of stdin (C99 §7.19.7.6). */
#include <stdio.h>

int getchar(void)
{
    return fgetc(stdin);
}
