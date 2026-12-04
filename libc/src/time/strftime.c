/* strftime: format's characters into s, each conversion replaced as C99 §7.23.3.5 says in the "C"
   locale (p7: %c is "%a %b %e %T %Y", %x "%m/%d/%y", %X "%T", %r "%I:%M:%S %p", %p "AM" or "PM",
   the names English); answers the characters written, the null character not counted, or 0, the
   array's contents indeterminate, when they and it do not fit in maxsize. The E and O modifiers are
   read and ignored, as p7 says the "C" locale does. The one time zone is UTC: %z is "+0000" and %Z
   "UTC". %Y, %G and %C write a year before 0 with its sign; %y and %g the last two digits of its
   magnitude. A conversion C99 does not define is written as it stands.

   Compiled again with __MICA_WIDE_BUILD defined, it is wcsftime (C99 §7.24.5.1, docs/libc.md
   § Porting): the format and the array are wide characters, the format's copied as they are, and
   every character a conversion writes is ASCII. */
#include "__time.h"

/* A character of the format and the array, a literal of them, and the function. */
#ifdef __MICA_WIDE_BUILD
#include <wchar.h>
#define CHAR wchar_t
#define T(s) L##s
#define STRFTIME wcsftime
#else
#define CHAR char
#define T(s) s
#define STRFTIME strftime
#endif

/* The array, how much of it is written, its size, and whether something did not fit. */
struct out {
    CHAR *s;
    size_t n;
    size_t max;
    int full;
};

/* c, keeping room for the null character. */
static void put(struct out *o, CHAR c)
{
    if (o->n + 1 < o->max)
        o->s[o->n++] = c;
    else
        o->full = 1;
}

/* At most n characters of s. */
static void text(struct out *o, const char *s, int n)
{
    while (n-- && *s)
        put(o, *s++);
}

/* v as printf's "%*.*d" writes it with width w and precision d. */
static void num(struct out *o, long v, int w, int d)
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
        put(o, ' ');
    if (v < 0)
        put(o, '-');
    while (n)
        put(o, b[--n]);
}

static int leap(long y)
{
    return y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
}

/* The week of the year whose weeks start on day `first` (0 Sunday, %U; 1 Monday, %W), the first such
   day of the year starting week 1 and the days before it in week 0: the day's place in its week is
   counted from `first`, and the weeks begun by the day's are counted up to it. */
static int week(const struct tm *tm, int first)
{
    return (tm->tm_yday + 7 - (tm->tm_wday + 7 - first) % 7) / 7;
}

/* The ISO 8601 week of *tm (%V), and in *year the year it belongs to (%G). Weeks start on Monday
   and week 1 holds January 4th (C99 §7.23.3.5p3), so a week belongs to the year its Thursday is in,
   and its number counts the weeks to that Thursday: late December may be in week 1 of the next
   year, early January in week 52 or 53 of the one before. */
static int iso_week(const struct tm *tm, long *year)
{
    long y = tm->tm_year + 1900L;
    int thursday = tm->tm_yday - (tm->tm_wday + 6) % 7 + 3;

    if (thursday < 0) {
        y--;
        thursday += 365 + leap(y);
    } else if (thursday >= 365 + leap(y)) {
        thursday -= 365 + leap(y);
        y++;
    }
    *year = y;
    return thursday / 7 + 1;
}

static void format(struct out *o, const CHAR *f, const struct tm *tm)
{
    long y;
    int c;

    for (; *f; f++) {
        if (*f != '%') {
            put(o, *f);
            continue;
        }
        if (f[1] == 'E' || f[1] == 'O')
            f++;
        c = *++f;
        switch (c) {
        case 'a':
        case 'A':
            text(o, (unsigned)tm->tm_wday < 7 ? __mica_time_names[tm->tm_wday] : "?", c == 'a' ? 3 : 9);
            break;
        case 'b':
        case 'h':
        case 'B':
            text(o, (unsigned)tm->tm_mon < 12 ? __mica_time_names[7 + tm->tm_mon] : "?", c == 'B' ? 9 : 3);
            break;
        case 'c':
            format(o, T("%a %b %e %T %Y"), tm);
            break;
        case 'C':
            num(o, (tm->tm_year + 1900L) / 100, 0, 2);
            break;
        case 'd':
            num(o, tm->tm_mday, 0, 2);
            break;
        case 'D':
        case 'x':
            format(o, T("%m/%d/%y"), tm);
            break;
        case 'e':
            num(o, tm->tm_mday, 2, 1);
            break;
        case 'F':
            format(o, T("%Y-%m-%d"), tm);
            break;
        case 'g':
        case 'G':
            iso_week(tm, &y);
            if (c == 'g')
                num(o, y < 0 ? -(y % 100) : y % 100, 0, 2);
            else
                num(o, y, 0, 1);
            break;
        case 'H':
            num(o, tm->tm_hour, 0, 2);
            break;
        case 'I':
            num(o, (tm->tm_hour + 11) % 12 + 1, 0, 2);
            break;
        case 'j':
            num(o, tm->tm_yday + 1, 0, 3);
            break;
        case 'm':
            num(o, tm->tm_mon + 1, 0, 2);
            break;
        case 'M':
            num(o, tm->tm_min, 0, 2);
            break;
        case 'n':
            put(o, '\n');
            break;
        case 'p':
            text(o, tm->tm_hour < 12 ? "AM" : "PM", 2);
            break;
        case 'r':
            format(o, T("%I:%M:%S %p"), tm);
            break;
        case 'R':
            format(o, T("%H:%M"), tm);
            break;
        case 'S':
            num(o, tm->tm_sec, 0, 2);
            break;
        case 't':
            put(o, '\t');
            break;
        case 'T':
        case 'X':
            format(o, T("%H:%M:%S"), tm);
            break;
        case 'u':
            num(o, tm->tm_wday ? tm->tm_wday : 7, 0, 1);
            break;
        case 'U':
            num(o, week(tm, 0), 0, 2);
            break;
        case 'V':
            num(o, iso_week(tm, &y), 0, 2);
            break;
        case 'w':
            num(o, tm->tm_wday, 0, 1);
            break;
        case 'W':
            num(o, week(tm, 1), 0, 2);
            break;
        case 'y':
            y = (tm->tm_year + 1900L) % 100;
            num(o, y < 0 ? -y : y, 0, 2);
            break;
        case 'Y':
            num(o, tm->tm_year + 1900L, 0, 1);
            break;
        case 'z':
            text(o, "+0000", 5);
            break;
        case 'Z':
            text(o, "UTC", 3);
            break;
        case '%':
            put(o, '%');
            break;
        case '\0':
            /* A lone % ends the format. */
            put(o, '%');
            return;
        default:
            put(o, '%');
            put(o, (CHAR)c);
            break;
        }
    }
}

size_t STRFTIME(CHAR *restrict s, size_t maxsize, const CHAR *restrict format_,
                const struct tm *restrict timeptr)
{
    struct out o;

    o.s = s;
    o.n = 0;
    o.max = maxsize;
    o.full = 0;
    format(&o, format_, timeptr);
    if (o.full || o.n >= maxsize)
        return 0;
    s[o.n] = 0;
    return o.n;
}
