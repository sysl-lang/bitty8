/* isprint: a printing character, space included (C99 §7.4.1.8, in the "C" locale): space to ~. */
#include <ctype.h>

int isprint(int c)
{
    return c >= ' ' && c < 127;
}
