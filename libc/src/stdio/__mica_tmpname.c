/* __mica_tmpname: the name of temporary file n, below TMP_MAX, written at s — tmp and n in three
   decimal digits, tmp000 to tmp999, L_tmpnam bytes with the NUL — for tmpnam and tmpfile (docs/libc.md
   § Temporary files). Answers s. */
#include "__stdio.h"

char *__mica_tmpname(char *s, unsigned n)
{
    char *p = s + 6;

    *p = '\0';
    while (p != s + 3) {
        *--p = (char)('0' + n % 10);
        n /= 10;
    }
    s[0] = 't';
    s[1] = 'm';
    s[2] = 'p';
    return s;
}
