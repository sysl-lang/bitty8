/* asctime: *timeptr as C99 §7.23.3.1's algorithm writes it, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n" of the
   day's and month's names, tm_mday, tm_hour, tm_min, tm_sec and the year, "Sun Sep 16 01:03:52
   1973\n", in a static array each call overwrites. The digits are written here rather than by
   sprintf, so a program calling asctime links none of printf. Where C99 leaves the result undefined
   the array is still never overrun: a field out of its range is written in full, a day or month
   number with no name as "???", and the year is tm_year + 1900 computed in a long. */
#include "__time.h"

static char r[7 + 4 * 3 * sizeof(int) + 3 * sizeof(long) + 6];

/* v at p as printf's "%*.*d" writes it with width w and precision d; answers the end. */
static char *put(char *p, long v, int w, int d)
{
    char b[12];
    int n = 0;
    unsigned long u = v < 0 ? 0UL - (unsigned long)v : (unsigned long)v;

    do {
        b[n++] = (char)('0' + u % 10);
        u /= 10;
    } while (u);
    while (n < d)
        b[n++] = '0';
    for (w -= n + (v < 0); w > 0; w--)
        *p++ = ' ';
    if (v < 0)
        *p++ = '-';
    while (n)
        *p++ = b[--n];
    return p;
}

/* The first three letters of name. */
static char *abbr(char *p, const char *name)
{
    p[0] = name[0];
    p[1] = name[1];
    p[2] = name[2];
    return p + 3;
}

char *asctime(const struct tm *timeptr)
{
    char *p = r;

    p = abbr(p, (unsigned)timeptr->tm_wday < 7 ? __mica_time_names[timeptr->tm_wday] : "???");
    *p++ = ' ';
    p = abbr(p, (unsigned)timeptr->tm_mon < 12 ? __mica_time_names[7 + timeptr->tm_mon] : "???");
    p = put(p, timeptr->tm_mday, 3, 1);
    *p++ = ' ';
    p = put(p, timeptr->tm_hour, 0, 2);
    *p++ = ':';
    p = put(p, timeptr->tm_min, 0, 2);
    *p++ = ':';
    p = put(p, timeptr->tm_sec, 0, 2);
    *p++ = ' ';
    p = put(p, timeptr->tm_year + 1900L, 0, 1);
    p[0] = '\n';
    p[1] = '\0';
    return r;
}
