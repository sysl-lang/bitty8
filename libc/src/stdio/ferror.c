/* ferror: nonzero when f's error indicator is set (C99 §7.19.10.3). */
#include "__stdio.h"

int ferror(FILE *f)
{
    return f->flags & __MICA_ERR;
}
