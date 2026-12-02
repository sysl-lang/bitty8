/* rewind: f moved to the start of its file as fseek(f, 0L, SEEK_SET) moves it, and its error
   indicator cleared, whether or not the move succeeded (C99 §7.19.9.5). */
#include "__stdio.h"

void rewind(FILE *f)
{
    fseek(f, 0L, SEEK_SET);
    f->flags &= ~__MICA_ERR;
}
