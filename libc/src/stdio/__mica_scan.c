/* __mica_scan: the core of the scanf family (C99 §7.19.6.2, docs/libc.md § Formatted input), and
   compiled again with __MICA_WIDE_BUILD defined, __mica_wscan, the wscanf family's (§7.24.2.2), which
   reads a wide format over wide characters (docs/libc.md § Porting). It
   reads from in — a stream, or a string whose NUL is its end of file — as format directs, storing
   through the pointers at ap, and answers the number of input items assigned, or EOF when an input
   failure comes before the first conversion. At most one character is read past an input item and
   pushed back (§7.19.6.2p9): an item that is only the beginning of a matching sequence — "-", "0x",
   "1e+" — is a matching failure, its characters read. The floating conversions are
   __mica_scan_float's, reached through __mica_scan_hook when the program links it (__mica_wscan_float's
   and __mica_wscan_hook for __mica_wscan). A %c, %s or %[ whose characters change width on the way —
   %lc, %ls and %l[ of a narrow format, c, s and [ without l of a wide one — stores through
   __mica_scan_wide, reached through __mica_scan_wide_hook when the program links it. */
#include <stdarg.h>
#include <stddef.h>
#include "__stdio.h"

#ifdef __MICA_WIDE_BUILD
int __mica_wscan_get(struct __mica_wscan *in)
{
    wint_t c = WEOF;

    if (in->left) {
        if (in->file)
            c = fgetwc(in->file);
        else if (*in->s && *in->s != WEOF)
            c = *in->s++;
        if (c != WEOF) {
            in->left--;
            in->count++;
            return (int)c;
        }
    }
    return EOF;
}

void __mica_wscan_unget(struct __mica_wscan *in, int c)
{
    if (c == EOF)
        return;
    in->count--;
    if (in->file)
        ungetwc((wint_t)c, in->file);
    else
        in->s--;
}

/* A character as the wide store takes it. */
#define keep(c, p, k, mode) __mica_scan_wide(c, p, k, mode)
#else
int __mica_scan_get(struct __mica_scan *in)
{
    unsigned char c;

    if (!in->left)
        return EOF;
    if (in->file) {
        if (!__mica_get(in->file, (char *)&c, 1))
            return EOF;
    } else {
        if (!*in->s)
            return EOF;
        c = *in->s++;
    }
    in->left--;
    in->count++;
    return c;
}

void __mica_scan_unget(struct __mica_scan *in, int c)
{
    if (c == EOF)
        return;
    in->count--;
    if (in->file) {
        in->file->back = (unsigned char)c;
        in->file->flags |= __MICA_BACK;
    } else
        in->s--;
}

/* c stored as `mode` says: with bit 0 (l) through __mica_scan_wide (__mica_scan_conv), else as the
   byte at p + *k, *k moving past it, nothing stored where p is null. */
static int keep(int c, char *p, size_t *k, int mode)
{
    if (mode)
        return __mica_scan_wide_hook(c, p, k, 1);
    if (p)
        p[*k] = (char)c;
    ++*k;
    return 0;
}
#endif

/* Whether c is white space in the "C" locale, as isspace says. */
static int space(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

/* Reads white space, pushing back the first other character; answers it, or EOF. */
static int skip(__MICA_SCAN *in)
{
    int c;

    while (space(c = __MICA_SCAN_GET(in)))
        ;
    __MICA_SCAN_UNGET(in, c);
    return c;
}

/* Whether c is in the scan list [s, end): each character stands for itself, and one, a - and another
   for the characters from the first to the second; a - first or last is itself, and a range whose end
   is below its start holds the start alone. */
static int in_set(const __MICA_CHAR *s, const __MICA_CHAR *end, __MICA_UCHAR c)
{
    __MICA_UCHAR lo;

    while (s != end) {
        lo = (__MICA_UCHAR)*s++;
        if (c == lo)
            return 1;
        if (end - s > 1 && *s == '-') {
            if (c > lo && c <= (__MICA_UCHAR)s[1])
                return 1;
            s += 2;
        }
    }
    return 0;
}

/* The length modifiers, hh written H and ll q, and the bytes of the type each names; past them, int's. */
static const char mods[] = "HhlqjztL";
static const unsigned char sizes[] = { 1, sizeof(short), sizeof(long), sizeof(long long), sizeof(long long), sizeof(size_t),
                                       sizeof(ptrdiff_t), sizeof(long long), sizeof(int) };

/* The n low bytes of v stored at p, the least significant first. */
static void store(void *p, int n, unsigned long long v)
{
    unsigned char *d = p, *s = (unsigned char *)&v;

    while (n--)
        *d++ = *s++;
}

int __MICA_SCAN_CORE(__MICA_SCAN *in, const __MICA_CHAR *f, __mica_va_list ap)
{
    int assigned = 0, converted = 0, c, n, size, base, mode;
    size_t width;
    char mod, *p;

    for (; *f; f++) {
        in->left = (size_t)-1;
        if (space(*f)) {
            skip(in);
            continue;
        }
        if (*f != '%') {
            c = __MICA_SCAN_GET(in);
            if (c != (__MICA_UCHAR)*f)
                goto unmatched;
            continue;
        }

        p = 0;
        if (*++f == '*')
            f++;
        else if (*f != '%')
            p = va_arg(ap, char *);
        for (width = 0; *f >= '0' && *f <= '9'; f++)
            width = width * 10 + (size_t)(*f - '0');
        /* The length modifier: h, H for hh, l, q for ll, and j, z, t or L. */
        mod = 0;
        if (*f == 'h' || *f == 'l') {
            mod = *f;
            if (f[1] == *f)
                mod = *f++ == 'h' ? 'H' : 'q';
            f++;
        } else if (*f == 'j' || *f == 'z' || *f == 't' || *f == 'L')
            mod = *f++;
        for (n = 0; mods[n] && mods[n] != mod; n++)
            ;
        size = sizes[n];

        if (*f == 'n') {
            if (p)
                store(p, size, (unsigned long long)in->count);
            continue;
        }
        if (*f != 'c' && *f != '[' && skip(in) == EOF)
            goto input;
        if (width)
            in->left = width;
        base = 10;
        switch (*f) {
        case '%':
            c = __MICA_SCAN_GET(in);
            if (c != '%')
                goto unmatched;
            continue;
        case 'c':
        case 's':
        case '[': {
            const __MICA_CHAR *set = f, *end = f;
            size_t k = 0;
            int conv = *f;

            if (conv == '[') {
                if (*++set == '^')
                    set++;
                end = *set == ']' ? set + 1 : set;
                while (*end != ']')
                    if (!*end++)
                        goto matching;
                f = end;
            } else if (conv == 'c' && !width)
                in->left = 1;
            mode = mod == 'l';
#ifdef __MICA_WIDE_BUILD
            mode |= 2;
#else
            if (mode && !__mica_scan_wide_hook)
                goto matching;
#endif
            /* %c takes every character, %s up to white space, %[ those its list holds or, after ^, not;
               k counts what is stored, bytes or wide characters. */
            for (n = 0; (c = __MICA_SCAN_GET(in)) != EOF; n++) {
                if (conv == 's' ? space(c) : conv == '[' && in_set(set, end, (__MICA_UCHAR)c) == (set[-1] == '^'))
                    break;
                if (keep(c, p, &k, mode))
                    goto input;
            }
            __MICA_SCAN_UNGET(in, c);
            /* A multibyte character the conversion's end leaves incomplete is an encoding error. */
            if (mode && keep(EOF, p, &k, mode))
                goto input;
            /* None taken is an input failure at the end of the input, else a matching failure, as is
               %c's ending before its width. */
            if (conv == 'c' ? in->left != 0 : !n) {
                if (!n && c == EOF)
                    goto input;
                goto matching;
            }
            if (conv != 'c')
                keep(0, p, &k, mode);
            break;
        }
        case 'p':
            size = sizeof(void *);
            /* fall through */
        case 'x':
        case 'X':
            base = 16;
            goto integer;
        case 'o':
            base = 8;
            goto integer;
        case 'i':
            base = 0;
            /* fall through */
        case 'd':
        case 'u':
        integer: {
            unsigned long long v = 0;
            int neg = 0, any = 0, k;

            c = __MICA_SCAN_GET(in);
            if (c == '+' || c == '-') {
                neg = c == '-';
                c = __MICA_SCAN_GET(in);
            }
            if (c == '0' && (base == 0 || base == 16)) {
                any = 1;
                c = __MICA_SCAN_GET(in);
                if ((c | 32) == 'x') {
                    base = 16;
                    any = 0;
                    c = __MICA_SCAN_GET(in);
                } else if (!base)
                    base = 8;
            }
            if (!base)
                base = 10;
            for (;; c = __MICA_SCAN_GET(in)) {
                k = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99;
                if (k >= base)
                    break;
                v = v * (unsigned)base + (unsigned)k;
                any = 1;
            }
            __MICA_SCAN_UNGET(in, c);
            if (!any)
                goto matching;
            if (p)
                store(p, size, neg ? 0 - v : v);
            break;
        }
        case 'a':
        case 'A':
        case 'e':
        case 'E':
        case 'f':
        case 'F':
        case 'g':
        case 'G':
            if (!__MICA_SCAN_HOOK || !__MICA_SCAN_HOOK(in, mod, p))
                goto matching;
            break;
        default:
            goto matching;
        }
        converted = 1;
        if (p)
            assigned++;
    }
    return assigned;

unmatched:
    /* A character that is not the one the directive asks for stays unread. */
    if (c == EOF)
        goto input;
    __MICA_SCAN_UNGET(in, c);
matching:
    return assigned;
input:
    return converted ? assigned : EOF;
}
