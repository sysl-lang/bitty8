/* __mica_strtod: the core of strtod, strtof and strtold (C99 §7.20.1.3, docs/libc.md § strtod). It
   answers the bits of the double (single: of the float, in the low 32) that s spells, rounded once to
   nearest with ties to even, and sets *end, when end is not null, past what it read. With wide, s
   holds wchar_t and the subject sequence is wcstod's (C99 §7.24.4.1.1), a wide character past the
   basic character set matching none of its characters. The digits go through __mica_fpbegin,
   __mica_fpdigit and __mica_fpend (__fp.h) one at a time, which the scanf family's floating
   conversions call as they read a stream (docs/libc.md § Formatted input).

   A decimal is read as N · 10^d, N an integer of its first 768 significant digits; a digit past them
   that is not zero becomes a final 1, which leaves every comparison with a double or a halfway point
   between two as it was (each has at most 767 significant digits). With d >= 0 the value is the
   integer N · 5^d · 2^d; with d < 0 it is N · 2^s / 5^-d · 2^(-s+d), the quotient Q of the first
   factor found by long division with s chosen to give it 63 or 64 bits, and the remainder's being
   nonzero added below Q's last bit. Either way __mica_pack rounds the exact value once. The two big
   integers live in __mica_fpwork, 392 bytes each, and their inner loops are the __mica_big_* members,
   which a port may supply in assembly. A hexadecimal is read into 60 bits, the rest jammed into the last, and packed as well.

   Built for -mdouble=32 every result is a binary32 (strtod and strtold are strtof), and the work is
   done in 32-bit integers: a float or a halfway point between two has at most 113 significant digits,
   so N keeps 120; the significand gathered is 32 bits (a quotient of 31 or 32, eight hexadecimal
   digits), which __mica_packf rounds; and the big integers need at most 53 bytes each of the 128-byte
   area (docs/libc.md § The 32-bit double). */
#include <errno.h>
#include <stddef.h>
#include "__fp.h"

/* The most significant decimal digits kept, and the bytes of each big integer. Past the digit count
   BIG (nd + d) a value is beyond the largest result, below SMALL under half the least subnormal. The
   significand's type, its bits, the hexadecimal digits it gathers, and what rounds it. */
#if __SIZEOF_DOUBLE__ == 4
#define KEEP 120
#define BIG 40
#define SMALL (-46)
typedef unsigned long qword;
#define WBITS 32
#define HEXKEEP 8

float __mica_packf(unsigned long q, int e, int neg);

/* q · 2^e rounded once into binary32 by __mica_packf, as its bits. */
static unsigned long pack(unsigned long q, int e, int neg)
{
    union __mica_fbits v;

    v.f = __mica_packf(q, e, neg);
    return v.u;
}
#define PACK(q, e, neg, single) pack(q, e, neg)
#else
#define KEEP 768
#define BIG 310
#define SMALL (-324)
typedef unsigned long long qword;
#define WBITS 64
#define HEXKEEP 15
#define PACK(q, e, neg, single) __mica_pack(q, e, neg, single)
#endif
#define HALF (__MICA_FPWORK / 2)

/* The dividend, and the divisor (5^-d, shifted). */
static struct __mica_big r, t;

/* n's length without its leading zero bytes. */
static void trim(struct __mica_big *n)
{
    while (n->len && !n->at[n->len - 1])
        n->len--;
}

/* The bits of the trimmed n. */
static int bits(const struct __mica_big *n)
{
    int b = 8 * n->len;
    unsigned char top;

    if (!n->len)
        return 0;
    for (top = n->at[n->len - 1]; !(top & 0x80); top <<= 1)
        b--;
    return b;
}

/* n · 5^k: 125 at a time, then 5 for what is left. */
static void times5(struct __mica_big *n, long k)
{
    unsigned c, v;
    int i;

    for (; k >= 3; k -= 3)
        __mica_big_mul125(n);
    while (k-- > 0) {
        c = 0;
        for (i = 0; i < n->len; i++) {
            v = n->at[i];
            c += (v << 2) + v;
            n->at[i] = (unsigned char)c;
            c >>= 8;
        }
        if (c)
            n->at[n->len++] = (unsigned char)c;
    }
}

/* n shifted left by s bits. */
static void shl(struct __mica_big *n, int s)
{
    unsigned char *a = n->at;
    int by = s >> 3, i, len = n->len;
    unsigned c = 0, v;

    s &= 7;
    if (by) {
        for (i = len - 1; i >= 0; i--)
            a[i + by] = a[i];
        for (i = 0; i < by; i++)
            a[i] = 0;
        len += by;
    }
    if (s) {
        for (i = by; i < len; i++) {
            v = ((unsigned)a[i] << s) | c;
            a[i] = (unsigned char)v;
            c = v >> 8;
        }
        if (c)
            a[len++] = (unsigned char)c;
    }
    n->len = (unsigned short)len;
}

/* n shifted right by s bits, the bits shifted out dropped. */
static void shr(struct __mica_big *n, int s)
{
    unsigned char *a = n->at;
    int by = s >> 3, i, len = n->len;

    s &= 7;
    if (by >= len) {
        n->len = 0;
        return;
    }
    for (i = 0; i + by < len; i++)
        a[i] = a[i + by];
    len -= by;
    if (s)
        for (i = 0; i < len; i++)
            a[i] = (unsigned char)((a[i] >> s) | (i + 1 < len ? a[i + 1] << (8 - s) : 0));
    n->len = (unsigned short)len;
    trim(n);
}

/* Whether the trimmed a is at least the trimmed b. */
static int at_least(const struct __mica_big *a, const struct __mica_big *b)
{
    int i = a->len;

    if (a->len != b->len)
        return a->len > b->len;
    while (i--)
        if (a->at[i] != b->at[i])
            return a->at[i] > b->at[i];
    return 1;
}

/* Whether the string read is wide, and the bytes of each of its characters. */
static int wide, step;

/* The character i places past p: a char, or a wchar_t when wide. */
static int at(const char *p, int i)
{
    return wide ? (int)((const wchar_t *)p)[i] : p[i];
}

/* Whether p starts with the lowercase word w, in either case. */
static int word(const char *p, const char *w)
{
    int i;

    for (i = 0; w[i]; i++)
        if ((at(p, i) | 32) != w[i])
            return 0;
    return 1;
}

static int digit(int c)
{
    return c >= '0' && c <= '9';
}

/* c's value as a hexadecimal digit, or -1. */
static int hexit(int c)
{
    if (digit(c))
        return c - '0';
    c |= 32;
    return c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1;
}

/* An exponent's digits at *pp, after an optional sign, into *k, held within ±100000; *pp moves past
   them only when there is at least one digit. */
static void exponent(const char **pp, long *k)
{
    const char *p = *pp + step;
    int neg = 0, c = at(p, 0);
    long v = 0;

    if (c == '+' || c == '-') {
        neg = c == '-';
        p += step;
    }
    if (!digit(at(p, 0)))
        return;
    for (; digit(c = at(p, 0)); p += step)
        if (v < 100000)
            v = v * 10 + (c - '0');
    *k += neg ? -v : v;
    *pp = p;
}

/* The number being read, one character at a time (__mica_fpbegin, __mica_fpdigit): whether it is
   hexadecimal, whether its point has been read, the significand gathered so far — q for a hexadecimal,
   N in r for a decimal — with nd significant digits in it, the power d of 10 (of 2) that scales it, and
   the digits past those kept, or'ed into sticky. */
static int hex, after, nd, sticky;
static qword q;
static long d;

void __mica_fpbegin(int is_hex)
{
    hex = is_hex;
    after = 0;
    nd = 0;
    sticky = 0;
    q = 0;
    d = 0;
    r.at = __mica_fpwork;
    r.len = 0;
}

int __mica_fpdigit(int c)
{
    int v;

    if (c == '.') {
        if (after)
            return 0;
        after = 1;
        return 1;
    }
    if (hex) {
        /* The first 15 significant hexadecimal digits, 60 bits (8, 32 bits, for a binary32 double); any
           digit past them that is not 0 is jammed into the last bit, below at least 57 others (29). */
        v = hexit(c);
        if (v < 0)
            return 0;
        if (nd < HEXKEEP && (q || v)) {
            q = (q << 4) | (unsigned)v;
            nd++;
            if (after)
                d -= 4;
        } else if (nd == HEXKEEP) {
            sticky |= v;
            if (!after)
                d += 4;
        } else if (after)
            d -= 4;
        return 1;
    }
    /* Decimal: the significant digits into N, the point and the dropped digits moving d. */
    if (!digit(c))
        return 0;
    v = c - '0';
    if (nd < KEEP && (nd || v)) {
        __mica_big_mul10(&r, (unsigned)v);
        nd++;
        if (after)
            d--;
    } else if (nd == KEEP) {
        sticky |= v;
        if (!after)
            d++;
    } else if (after)
        d--;
    return 1;
}

unsigned long long __mica_fpspecial(int kind, int neg, int single)
{
    unsigned long long v = 0;
    /* The two top bytes, which hold the sign, the exponent and the quiet bit. */
    unsigned char *b = (unsigned char *)&v + (single ? 2 : 6);

    if (kind) {
        b[1] = 0x7F;
        b[0] = single ? (kind == 2 ? 0xC0 : 0x80) : (kind == 2 ? 0xF8 : 0xF0);
    }
    if (neg)
        b[1] |= 0x80;
    return v;
}

unsigned long long __mica_fpend(long k, int neg, int single)
{
    /* The state copied into locals, which the generated code reaches more cheaply than statics. */
    qword w = q;
    long e = d + k;
    int n = nd, j = sticky, s2, i, v;

    if (hex) {
        if (e > 4000)
            e = 4000;
        if (e < -4000)
            e = -4000;
        return PACK(w | (j != 0), (int)e, neg, single);
    }
    if (!n)
        return __mica_fpspecial(0, neg, single);
    if (j) {
        __mica_big_mul10(&r, 1);
        n++;
        e--;
    }
    /* Past these the value is beyond the largest double, or below half the least subnormal. */
    if (n + e > BIG || n + e < SMALL) {
        errno = ERANGE;
        return __mica_fpspecial(n + e > BIG, neg, single);
    }

    if (e >= 0) {
        /* N · 5^d · 2^d: its top 64 bits (WBITS), the rest jammed into the last. */
        times5(&r, e);
        i = bits(&r) - WBITS;
        j = 0;
        if (i > 0) {
            for (v = 0; v < i >> 3; v++)
                j |= r.at[v];
            j |= r.at[i >> 3] & ((1u << (i & 7)) - 1);
            shr(&r, i);
            e += i;
        }
        for (v = r.len; v > 0; v--)
            w = w << 8 | r.at[v - 1];
        return PACK(w | (j != 0), (int)e, neg, single);
    }

    /* N · 2^s / 5^-d: the quotient's bits, from the 64th (WBITS-th) down, by long division. */
    t.at = __mica_fpwork + HALF;
    t.at[0] = 1;
    t.len = 1;
    times5(&t, -e);
    s2 = WBITS - 1 - (bits(&r) - bits(&t));
    if (s2 >= 0)
        shl(&r, s2);
    else
        shl(&t, -s2);
    shl(&t, WBITS - 1);
    for (i = 0; i < WBITS; i++) {
        w += w;
        if (at_least(&r, &t)) {
            __mica_big_sub(&r, &t);
            trim(&r);
            w++;
        }
        __mica_big_half(&t);
        trim(&t);
    }
    return PACK(w | (r.len != 0), (int)(e - s2), neg, single);
}

unsigned long long __mica_strtod(const char *s, char **end, int single, int is_wide)
{
    const char *p = s;
    unsigned long long v = 0;
    long k = 0;
    int neg = 0, any = 0, h, c;

    wide = is_wide;
    step = is_wide ? (int)sizeof(wchar_t) : 1;
    while ((c = at(p, 0)) == ' ' || (c >= '\t' && c <= '\r'))
        p += step;
    if (c == '+' || c == '-') {
        neg = c == '-';
        p += step;
    }

    if (word(p, "inf")) {
        p += (word(p + 3 * step, "inity") ? 8 : 3) * step;
        v = __mica_fpspecial(1, neg, single);
        goto done;
    }
    if (word(p, "nan")) {
        const char *n = p + 3 * step;

        p = n;
        if (at(n, 0) == '(') {
            do {
                n += step;
                c = at(n, 0);
            } while (digit(c) || ((c | 32) >= 'a' && (c | 32) <= 'z') || c == '_');
            if (c == ')')
                p = n + step;
        }
        v = __mica_fpspecial(2, neg, single);
        goto done;
    }

    /* A hexadecimal has a digit after its 0x, or a point and a digit; then any is set at once. */
    h = at(p, 0) == '0' && (at(p, 1) | 32) == 'x' && (hexit(at(p, 2)) >= 0 || (at(p, 2) == '.' && hexit(at(p, 3)) >= 0));
    if (h)
        p += 2 * step;
    __mica_fpbegin(h);
    for (; __mica_fpdigit(c = at(p, 0)); p += step)
        any |= c != '.';
    if (!any) {
        p = s;
        goto done;
    }
    if ((at(p, 0) | 32) == (h ? 'p' : 'e'))
        exponent(&p, &k);
    v = __mica_fpend(k, neg, single);
done:
    if (end)
        *end = (char *)p;
    return v;
}
