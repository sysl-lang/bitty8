/* clearerr: f's end-of-file and error indicators cleared (C99 §7.19.10.1). */
#include "__stdio.h"

void clearerr(FILE *f)
{
    f->flags &= ~(__MICA_EOF | __MICA_ERR);
}
