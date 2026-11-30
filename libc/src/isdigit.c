/* isdigit: a decimal digit, 0-9 (C99 §7.4.1.5). */
#include <ctype.h>

int isdigit(int c)
{
    return c >= '0' && c <= '9';
}
