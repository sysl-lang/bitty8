/* __mica_strtoll: the core of strtoll, strtoull, strtoimax and strtoumax (C99 §7.20.1.4, §7.8.2.3), as
   __mica_strto is of strtol and strtoul, in 64 bits. It reads the subject sequence of s — white space,
   an optional sign, then the digits of base, which 0 makes 16 after 0x or 0X, 8 after a 0 and 10
   otherwise, and 16 lets begin with 0x or 0X — and answers its magnitude. *state gets bit 0 for a
   minus sign and bit 1 when the magnitude passed ULLONG_MAX, the digits still being read. *end, where
   end is not null, gets the address past the subject sequence, or s when there are no digits, as for
   a base outside 2 to 36. */
#include <stdlib.h>
#include <ctype.h>

unsigned long long __mica_strtoll(const char *s, char **end, int base, int *state)
{
    const char *p = s;
    unsigned long long n = 0, most, top;
    int any = 0, d;

    *state = 0;
    while (isspace(*p))
        p++;
    if (*p == '-' || *p == '+')
        *state = *p++ == '-';
    if ((base == 0 || base == 16) && p[0] == '0' && (p[1] == 'x' || p[1] == 'X') && isxdigit(p[2])) {
        p += 2;
        base = 16;
    } else if (base == 0)
        base = *p == '0' ? 8 : 10;
    if (base >= 2 && base <= 36) {
        /* n * base + d passes ULLONG_MAX exactly when n > most, or n == most and d > top. */
        most = 0xFFFFFFFFFFFFFFFFull / (unsigned)base;
        top = 0xFFFFFFFFFFFFFFFFull % (unsigned)base;
        for (;; p++) {
            d = isdigit(*p) ? *p - '0' : isalpha(*p) ? tolower(*p) - 'a' + 10 : 99;
            if (d >= base)
                break;
            any = 1;
            if (n > most || (n == most && (unsigned)d > top))
                *state |= 2;
            else
                n = n * (unsigned)base + (unsigned)d;
        }
    }
    if (end)
        *end = (char *)(any ? p : s);
    return n;
}
