/* isalpha: a letter, A-Z or a-z (C99 §7.4.1.2, in the "C" locale). */
#include <ctype.h>

int isalpha(int c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}
