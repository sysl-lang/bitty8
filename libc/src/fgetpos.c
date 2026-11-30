/* fgetpos: f's file position, as ftell answers it, stored at pos (C99 §7.19.9.1). Answers 0, or -1
   with ftell's errno and pos untouched. */
#include <stdio.h>

int fgetpos(FILE *f, fpos_t *pos)
{
    long p = ftell(f);

    if (p < 0)
        return -1;
    *pos = p;
    return 0;
}
