/* fflush: f's waiting output written, or, with f null, every open stream's; answers 0, or EOF when a
   write fails (C99 §7.19.5.2). A stream that is reading is left as it is. */
#include "__stdio.h"

int fflush(FILE *f)
{
    int r = 0;

    if (f)
        return __b8_flush(f);
    for (f = __b8_files; f != __b8_files + FOPEN_MAX; f++)
        if (f->flags & (__B8_R | __B8_W) && __b8_flush(f))
            r = EOF;
    return r;
}
