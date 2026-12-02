/* isalnum: a letter or a decimal digit (C99 §7.4.1.1, in the "C" locale). */
#include <ctype.h>

int isalnum(int c)
{
    return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
