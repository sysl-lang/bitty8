/* __mica_scan: the core of the scanf family (C99 §7.19.6.2, docs/libc.md § Formatted input). It
   reads from in — a stream, or a string whose NUL is its end of file — as format directs, storing
   through the pointers at ap, and answers the number of input items assigned, or EOF when an input
   failure comes before the first conversion. At most one character is read past an input item and
   pushed back (§7.19.6.2p9): an item that is only the beginning of a matching sequence — "-", "0x",
   "1e+" — is a matching failure, its characters read. The floating conversions are
   __mica_scan_float's, reached through __mica_scan_hook when the program links it.

   The set membership of %[ is adapted from IN_SCANSET in PDCLib's functions/_PDCLIB/_PDCLIB_scan.c
   (PDCLib, the Public Domain C Library, by Martin Baute and contributors, CC0 1.0,
   https://github.com/DevSolar/pdclib at commit 38b588d2f97ca5346ebebfd01f05f318ef116692); the rest is
   mica's own. */
#include <stdarg.h>
#include <stddef.h>
#include "__stdio.h"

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

/* Whether c is white space in the "C" locale, as isspace says. */
static int space(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

/* Reads white space, pushing back the first other character; answers it, or EOF. */
static int skip(struct __mica_scan *in)
{
    int c;

    while (space(c = __mica_scan_get(in)))
        ;
    __mica_scan_unget(in, c);
    return c;
}

/* Whether c is in the scan list [s, end): each character stands for itself, and a - between two
   stands for the characters from the first to the second; a - first or last is itself, and a range
   whose end is below its start holds the start alone. */
static int in_set(const char *s, const char *end, int c)
{
    int prev = -1;

    while (s != end)
        if (*s == '-' && prev >= 0 && s + 1 != end) {
            if (c > prev && c <= (unsigned char)s[1])
                return 1;
            prev = -1;
            s += 2;
        } else if (c == (prev = (unsigned char)*s++))
            return 1;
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

int __mica_scan(struct __mica_scan *in, const char *f, __mica_va_list ap)
{
    int assigned = 0, converted = 0, c, n, size, base;
    size_t width;
    char mod, *p;

    for (; *f; f++) {
        in->left = (size_t)-1;
        if (space(*f)) {
            skip(in);
            continue;
        }
        if (*f != '%') {
            c = __mica_scan_get(in);
            if (c != (unsigned char)*f)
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
            c = __mica_scan_get(in);
            if (c != '%')
                goto unmatched;
            continue;
        case 'c':
        case 's':
        case '[': {
            const char *set = f, *end = f;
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
            if (mod == 'l')
                goto matching;
            /* %c takes every character, %s up to white space, %[ those its list holds or, after ^, not. */
            for (n = 0; (c = __mica_scan_get(in)) != EOF; n++) {
                if (conv == 's' ? space(c) : conv == '[' && in_set(set, end, c) == (set[-1] == '^'))
                    break;
                if (p)
                    p[n] = (char)c;
            }
            __mica_scan_unget(in, c);
            /* None taken is an input failure at the end of the input, else a matching failure, as is
               %c's ending before its width. */
            if (conv == 'c' ? in->left != 0 : !n) {
                if (!n && c == EOF)
                    goto input;
                goto matching;
            }
            if (conv != 'c' && p)
                p[n] = '\0';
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

            c = __mica_scan_get(in);
            if (c == '+' || c == '-') {
                neg = c == '-';
                c = __mica_scan_get(in);
            }
            if (c == '0' && (base == 0 || base == 16)) {
                any = 1;
                c = __mica_scan_get(in);
                if ((c | 32) == 'x') {
                    base = 16;
                    any = 0;
                    c = __mica_scan_get(in);
                } else if (!base)
                    base = 8;
            }
            if (!base)
                base = 10;
            for (;; c = __mica_scan_get(in)) {
                k = c >= '0' && c <= '9' ? c - '0' : (c | 32) >= 'a' && (c | 32) <= 'z' ? (c | 32) - 'a' + 10 : 99;
                if (k >= base)
                    break;
                v = v * (unsigned)base + (unsigned)k;
                any = 1;
            }
            __mica_scan_unget(in, c);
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
            if (!__mica_scan_hook || !__mica_scan_hook(in, mod, p))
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
    __mica_scan_unget(in, c);
matching:
    return assigned;
input:
    return converted ? assigned : EOF;
}
