/* iscntrl: a control character (C99 §7.4.1.4, in the "C" locale, which is ASCII): 0 to 31 and 127
   (DEL). */
#include <ctype.h>

int iscntrl(int c)
{
    return (c >= 0 && c < ' ') || c == 127;
}
