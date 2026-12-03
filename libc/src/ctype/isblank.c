/* isblank: a standard blank character, space or horizontal tab (C99 §7.4.1.3, in the "C" locale). */
#include <ctype.h>

int isblank(int c)
{
    return c == ' ' || c == '\t';
}
