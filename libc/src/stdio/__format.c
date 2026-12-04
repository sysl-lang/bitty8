/* __format: the formatting core of the printf family (C99 §7.19.6.1, docs/libc.md § printf subset),
   and compiled again with __MICA_WIDE_BUILD defined, __mica_wformat, the wprintf family's (§7.24.2.1),
   which reads a wide format and writes wide characters (docs/libc.md § Porting).
   Conversions d i u x X o c s p %, the flags - 0 + space #, a field width (or *, where a negative one
   is the - flag), a precision (or *, where a negative one is none) for s and the integer conversions,
   and the length modifiers h and hh, and l, ll and j for every integer conversion but p. The floating
   conversions a A e E f F g G, with no length modifier, l or L, are __mica_format_float's, reached
   through __mica_float_hook when the program links it (docs/libc.md § Floating conversions). A
   conversion outside the set, an l, ll or j before p, ll, j or L before c or s among them, is written
   as it stands. %lc and %ls are __mica_format_wide's, reached through __mica_wide_hook when the program
   links it (docs/libc.md § Formatted output), as are every c and s of __mica_wformat. */
#include <stdarg.h>
#include <limits.h>
#include "__stdio.h"

/* The flags, each the bit of its place in flag_chars. */
#define LEFT __MICA_LEFT
#define ZERO __MICA_ZERO
#define PLUS __MICA_PLUS
#define SPACE __MICA_SPACE
#define ALT __MICA_ALT

static const char flag_chars[] = "-0+ #";

/* The writer of c and s conversions that convert between the widths, whether it writes a conversion
   of length modifier l, and what it is told: in a narrow format the hook, for l alone, told a wide
   argument, written as bytes; in a wide format the writer itself, for no modifier, h, hh or l, told
   to write wide characters and whether the argument is narrow (no l). The formatter is told whether
   its argument is a long double, L. */
#ifdef __MICA_WIDE_BUILD
#define WRITER __mica_format_wide
#define WRITES(l) ((l) < 2)
#define MODE(i, l) ((i) < 8 ? (l) == 3 : 2 | !(l))
#else
#define WRITER __mica_wide_hook
#define WRITES(l) ((l) == 1)
#define MODE(i, l) ((l) == 3)
#endif

/* The integer conversions, the signed ones first and %p last, and the base of each. */
static const char int_chars[] = "dioxXup";
static const unsigned char bases[] = { 10, 10, 8, 16, 16, 10, 16 };

/* The sink and the arguments of the __format call in progress. Held here rather than passed to every
   helper, which keeps the code small; nothing __format calls formats again, so one call at a time is
   all there is. */
static __MICA_SINK *sink;
static va_list args;

#ifdef __MICA_WIDE_BUILD
/* c to the sink: put on its stream, or stored while there is room. */
static void put(wchar_t c)
{
    struct __mica_wsink *s = sink;

    if (s->file) {
        if (fputwc(c, s->file) == WEOF)
            s->count |= INT_MIN;
    } else if (s->room) {
        *s->at++ = c;
        s->room--;
    }
    s->count++;
}

/* n characters from p, p moving on by step after each: the n bytes at p, each its wide character
   (the "C" locale's basic characters are the same in both), when step is 1, n copies of *p when it
   is 0, and the n wide characters at p when it is 2. Nothing when n is not positive. */
static void put_n(const char *p, int n, int step)
{
    while (n-- > 0) {
        put(step == 2 ? *(const wchar_t *)p : (unsigned char)*p);
        p += step;
    }
}
#else
/* c to the sink: stored while there is room, and when a stream sink's buffer is full it is put on
   the stream. */
static void put(char c)
{
    struct __sink *s = sink;

    if (!s->room && s->file) {
        s->at -= __SINK_BUFFER;
        __mica_put(s->file, s->at, __SINK_BUFFER);
        s->room = __SINK_BUFFER;
    }
    if (s->room) {
        *s->at++ = c;
        s->room--;
    }
    s->count++;
}

/* n bytes from p, p moving on by step after each: the n bytes at p when step is 1, n copies of *p
   when it is 0. Nothing when n is not positive. */
static void put_n(const char *p, int n, int step)
{
    while (n-- > 0) {
        put(*p);
        p += step;
    }
}
#endif

/* The index of c in the string set, or of the set's NUL when c is not in it (a NUL c among them). */
static int find(const char *set, __MICA_CHAR c)
{
    int i = 0;

    while (set[i] && set[i] != c)
        i++;
    return i;
}

/* The next argument, as the word every argument the set converts without l is (docs/abi.md § Calls):
   an int, an unsigned int or a pointer. One call in place of a va_arg at each use keeps the code
   small. With a 32-bit int (-mint32) an int is two words and a pointer one, so a pointer is read by
   ptr_arg. */
static unsigned arg(void)
{
    return va_arg(args, unsigned);
}

#if __SIZEOF_INT__ != __SIZEOF_POINTER__
static const char *ptr_arg(void)
{
    return va_arg(args, const char *);
}
#else
#define ptr_arg() ((const char *)arg())
#endif

/* A width or a precision at *f — a decimal number, or * and the next argument — and *f moved past
   it. */
static int field(const __MICA_CHAR **f)
{
    int n = 0;

    if (**f == '*') {
        ++*f;
        return (int)arg();
    }
    while (**f >= '0' && **f <= '9')
        n = n * 10 + (*(*f)++ - '0');
    return n;
}

int __MICA_FORMAT(__MICA_SINK *s, const __MICA_CHAR *f, va_list ap)
{
    /* Room for the 22 octal digits of the largest unsigned long long. */
    char digits[22];
    char lead[2];

    sink = s;
    va_copy(args, ap);
    for (; *f; f++) {
        const __MICA_CHAR *spec = f;
        const char *body = digits;
        const char *prefix = lead;
        int width, prec = -1, len = 1, pre = 0, zeros = 0, pad, i;
        unsigned flags = 0, hh = 0, l = 0, w;
#if __SIZEOF_INT__ != __SIZEOF_SHORT__
        unsigned h = 0;
#endif
        unsigned long lv;
        unsigned long long v;
        __mica_conv *hook;
        __MICA_CHAR c = *f;

        if (c != '%') {
            put(c);
            continue;
        }
        while ((i = find(flag_chars, *++f)) < 5)
            flags |= 1u << i;
        width = field(&f);
        if (width < 0) {
            flags |= LEFT;
            width = -width;
        }
        if (*f == '.') {
            f++;
            prec = field(&f);
        }
        /* l is 1, ll and j (intmax_t is long long) 2, L 3; h changes nothing where int is as wide as
           short. */
        if (*f == 'l') {
            l = 1;
            if (*++f == 'l') {
                l = 2;
                f++;
            }
        } else if (*f == 'j') {
            l = 2;
            f++;
        } else if (*f == 'L') {
            l = 3;
            f++;
        } else if (*f == 'h' && *++f == 'h') {
            hh = 1;
            f++;
        }
#if __SIZEOF_INT__ != __SIZEOF_SHORT__
        /* One h, which the test above stepped past: the value is converted to a short. */
        else if (f[-1] == 'h')
            h = 1;
#endif
        c = *f;
        /* A floating conversion with no length modifier, l or L (no h, hh, ll or j, which leave l 2 or
           an h just before it), when the program has the formatter; and c and s with l — in a wide
           format with any length modifier but ll, j and L — when it has the writer of wide characters
           (WRITER). Either answers 0, or INT_MIN for an encoding error, which leaves the count
           negative. */
        i = find("aAeEfFgGcs", c);
        hook = i < 8 ? (l != 2 && f[-1] != 'h' ? __mica_float_hook : 0) : i < 10 && WRITES(l) ? WRITER : 0;
        if (hook) {
            s->count |= hook(c, flags, width, prec, &args, MODE(i, l), put_n);
            continue;
        }
        i = find(int_chars, c);
        /* l, ll, j or L before anything but d i o x X u is outside the set; c = 1 sends it there. */
        if ((l == 3 || (l && i > 5)) && c) {
            i = 7;
            c = 1;
        }
        if (i < 7) {
            const char *hex = c == 'X' ? "0123456789ABCDEF" : "0123456789abcdef";
            unsigned base = bases[i];
            char *d = digits + sizeof digits;

            if (l == 2)
                v = va_arg(args, unsigned long long);
            else {
                if (l)
                    lv = va_arg(args, unsigned long);
                else {
#if __SIZEOF_INT__ != __SIZEOF_POINTER__
                    w = i == 6 ? (unsigned)ptr_arg() : arg();
#else
                    w = arg();
#endif
#if __SIZEOF_INT__ != __SIZEOF_SHORT__
                    if (h && i < 6)
                        w = i < 2 ? (unsigned)(short)w : (unsigned short)w;
#endif
                    if (hh && i < 6)
                        w = i < 2 ? (unsigned)(signed char)w : (unsigned char)w;
                    lv = i < 2 ? (unsigned long)(int)w : w;
                }
                /* A signed value is sign-extended, so one walk of the digits serves every width. */
                v = i < 2 ? (unsigned long long)(long)lv : lv;
            }
            if (i == 6) {
                prefix = "0x";
                pre = 2;
                prec = 4;
            } else {
                if (i < 2) {
                    /* No sign, then +, space, and + again for both. */
                    lead[0] = "\0+ +"[(flags >> 2) & 3];
                    if ((long long)v < 0) {
                        v = 0ull - v;
                        lead[0] = '-';
                    }
                    if (lead[0])
                        pre = 1;
                } else if (flags & ALT && base == 16 && v) {
                    lead[0] = '0';
                    lead[1] = c;
                    pre = 2;
                }
            }
            for (len = 0; v; len++) {
                *--d = hex[v % base];
                v /= base;
            }
            body = d;
            if (prec < 0)
                prec = 1;
            else
                flags &= ~ZERO;
            if (prec > len)
                zeros = prec - len;
            if (flags & ALT && base == 8 && !zeros)
                zeros = 1;
        }
#ifndef __MICA_WIDE_BUILD
        else if (c == 'c')
            digits[0] = (char)arg();
        else if (c == 's') {
            body = ptr_arg();
            if (!body)
                body = "(null)";
            for (len = 0; len != prec && body[len]; len++)
                ;
        }
#endif
        else if (c == '%')
            body = "%";
        else {
            if (!c)
                f--;
#ifdef __MICA_WIDE_BUILD
            put_n((const char *)spec, (int)(f - spec) + 1, 2);
            continue;
#else
            body = spec;
            len = (int)(f - spec) + 1;
            width = 0;
#endif
        }
        pad = width - pre - zeros - len;
        if ((flags & (ZERO | LEFT)) == ZERO && pad > 0) {
            zeros += pad;
            pad = 0;
        }
        if (!(flags & LEFT)) {
            put_n(" ", pad, 0);
            pad = 0;
        }
        put_n(prefix, pre, 1);
        put_n("0", zeros, 0);
        put_n(body, len, 1);
        put_n(" ", pad, 0);
    }
    va_end(args);
    return s->count;
}
