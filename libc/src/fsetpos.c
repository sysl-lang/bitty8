/* fsetpos: f moved to the position fgetpos stored at pos (C99 §7.19.9.3), as fseek from the start
   moves it; answers fseek's 0, or -1 with errno set. */
#include <stdio.h>

int fsetpos(FILE *f, const fpos_t *pos)
{
    return fseek(f, *pos, SEEK_SET);
}
