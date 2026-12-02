/* setbuf: setvbuf with buf, BUFSIZ bytes, fully buffered, or unbuffered when buf is null
   (C99 §7.19.5.5). */
#include <stdio.h>

void setbuf(FILE *f, char *buf)
{
    setvbuf(f, buf, buf ? _IOFBF : _IONBF, BUFSIZ);
}
