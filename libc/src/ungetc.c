/* ungetc: c, as an unsigned char, pushed back onto f to be the next byte read; the end-of-file
   indicator is cleared (C99 §7.19.7.11). One byte is pushed back at a time: answers that byte, or EOF
   — nothing pushed — when c is EOF, a byte already waits, or f cannot read. */
#include "__stdio.h"

int ungetc(int c, FILE *f)
{
    if (c == EOF || __b8_in(f) || f->flags & __B8_BACK)
        return EOF;
    f->back = (unsigned char)c;
    f->flags = (f->flags | __B8_BACK) & ~__B8_EOF;
    return f->back;
}
