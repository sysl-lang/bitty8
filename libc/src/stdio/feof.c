/* feof: nonzero when f's end-of-file indicator is set (C99 §7.19.10.2). */
#include "__stdio.h"

int feof(FILE *f)
{
    return f->flags & __MICA_EOF;
}
