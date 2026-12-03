/* __mica_strtoll: the core of strtoll, strtoull, strtoimax and strtoumax (C99 §7.20.1.4, §7.8.2.3), and
   with wide of wcstoll, wcstoull, wcstoimax and wcstoumax (§7.24.4.1.2, §7.8.2.4), as __mica_strto is
   of strtol and strtoul, in 64 bits. With wide, s holds wchar_t, a wide character past the basic
   character set being in no class. It reads the subject sequence of s — white space, an optional sign,
   then the digits of base, which 0 makes 16 after 0x or 0X, 8 after a 0 and 10 otherwise, and 16 lets
   begin with 0x or 0X — and answers its magnitude. *state gets bit 0 for a minus sign and bit 1 when
   the magnitude passed ULLONG_MAX, the digits still being read. *end, where end is not null, gets the
   address past the subject sequence, or s when there are no digits, as for a base outside 2 to 36. */
#include <stdlib.h>
#include <ctype.h>

/* The character i places past p: a char, or with wide a wchar_t. */
static int at(const char *p, int i, int wide)
{
    return wide ? (int)((const wchar_t *)p)[i] : p[i];
}

unsigned long long __mica_strtoll(const char *s, char **end, int base, int *state, int wide)
{
    const char *p = s;
    unsigned long long n = 0, most, top;
    int any = 0, d, c, step = wide ? (int)sizeof(wchar_t) : 1;

    *state = 0;
    while (isspace(at(p, 0, wide)))
        p += step;
    c = at(p, 0, wide);
    if (c == '-' || c == '+') {
        *state = c == '-';
        p += step;
    }
    if ((base == 0 || base == 16) && at(p, 0, wide) == '0' && (at(p, 1, wide) | 32) == 'x' && isxdigit(at(p, 2, wide))) {
        p += 2 * step;
        base = 16;
    } else if (base == 0)
        base = at(p, 0, wide) == '0' ? 8 : 10;
    if (base >= 2 && base <= 36) {
        /* n * base + d passes ULLONG_MAX exactly when n > most, or n == most and d > top. */
        most = 0xFFFFFFFFFFFFFFFFull / (unsigned)base;
        top = 0xFFFFFFFFFFFFFFFFull % (unsigned)base;
        for (;; p += step) {
            c = at(p, 0, wide);
            d = isdigit(c) ? c - '0' : isalpha(c) ? tolower(c) - 'a' + 10 : 99;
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
