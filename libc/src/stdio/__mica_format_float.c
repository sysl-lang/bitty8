/* __mica_format_float: the printf family's floating conversions a A e E f F g G (C99 §7.19.6.1,
   docs/libc.md § Floating conversions). __format calls it through __mica_float_hook, so only a program
   that may print a floating value links it.

   e, f and g are exact. A finite value is m · 2^e with m odd, and every digit of its decimal expansion
   is built in __mica_fpwork, one a byte. For e >= 0 the integer m · 2^e is built in base-10000 limbs —
   m by doubling and adding its bits, then times 4 at a time — and written out as digits. For e < 0,
   m's digits are divided by 2^12 at a time, each quotient exact and the remainder giving the twelve
   digits it appends, the last division by what is left. A double's expansion has at most 767
   significant digits (the subnormal just below DBL_MIN) and an integer at most 309, so the 784-byte
   area holds any of them with a division's twelve digits in hand. The digits are then rounded once, to
   nearest with ties to even, at the place the conversion and its precision ask, and written with as
   many zeros as that place lies beyond them. a is written from the bits, rounded the same way. The two
   inner loops are __mica_halve12 and __mica_quadruple, members a port may supply in assembly. */
#include <stdarg.h>
#include "__stdio.h"
#include "__fp.h"

#define dig __mica_fpwork

/* The expansion: dig[0..n) and the point; n is 0 for zero. The limbs lie past the digits' room. */
static struct __mica_dec dec;

/* The integer in limbs doubled, plus bit. */
static void twice(unsigned bit)
{
    unsigned c = bit, t;
    int i;

    for (i = 0; i < dec.limbs; i++) {
        t = dec.limb[i];
        t += t + c;
        c = t >= 10000;
        if (c)
            t -= 10000;
        dec.limb[i] = (unsigned short)t;
    }
    if (c)
        dec.limb[dec.limbs++] = 1;
}

/* The integer in limbs as the digits, the point after the last. */
static void digits_of_limbs(void)
{
    static const unsigned short tens[] = { 1000, 100, 10, 1 };
    unsigned t;
    int i, k, n = 0;

    for (i = dec.limbs - 1; i >= 0; i--) {
        t = dec.limb[i];
        for (k = 0; k < 4; k++) {
            unsigned char d = 0;

            while (t >= tens[k]) {
                t -= tens[k];
                d++;
            }
            if (n || d)
                dig[n++] = d;
        }
    }
    dec.n = (unsigned short)n;
    dec.point = (short)n;
}

/* The value divided by 2^s, s 1 to 11, as __mica_halve12 divides by 2^12, with a shift by a variable:
   the one division that is not by 2^12. */
static void halve(int s)
{
    unsigned char *p = dig;
    unsigned char *q = dig;
    unsigned char *end = dig + dec.n;
    unsigned mask = (1u << s) - 1, r = 0, t;
    int i = 0;

    while (p != end || i < s) {
        t = (r << 3) + (r << 1);
        if (p != end)
            t += *p++;
        else
            i++;
        r = t & mask;
        t >>= s;
        if (q == dig && !t)
            dec.point--;
        else
            *q++ = (unsigned char)t;
    }
    dec.n = (unsigned short)(q - dig);
}

/* The digits of the finite nonzero magnitude m · 2^e. */
static void expand(unsigned long long m, int e)
{
    int b = 63;

    while (!(m & 1)) {
        m >>= 1;
        e++;
    }
    while (!((m >> b) & 1))
        b--;
    dec.at = dig;
    dec.limb = (unsigned short *)(dig + 400);
    dec.limbs = 0;
    for (; b >= 0; b--)
        twice((unsigned)(m >> b) & 1);
    for (; e > 1; e -= 2)
        __mica_quadruple(&dec);
    if (e == 1)
        twice(0);
    digits_of_limbs();
    for (; e <= -12; e += 12) {
        __mica_halve12(&dec);
        while (!dig[dec.n - 1])
            dec.n--;
    }
    if (e < 0) {
        halve(-e);
        while (!dig[dec.n - 1])
            dec.n--;
    }
}

/* The value rounded to its first keep digits, to nearest with ties to even: keep may be 0 or less, the
   rounding place then lying at or above the first digit. A carry out of the top digit is a new digit
   1, the point moving up. */
static void round_to(int keep)
{
    int i, up, n = dec.n;

    if (keep >= n)
        return;
    if (keep < 0) {
        dec.n = 0;
        return;
    }
    up = dig[keep] > 5;
    if (dig[keep] == 5) {
        up = keep && (dig[keep - 1] & 1);
        for (i = keep + 1; i < n; i++)
            if (dig[i])
                up = 1;
    }
    n = keep;
    if (up) {
        while (n && dig[n - 1] == 9)
            n--;
        if (n)
            dig[n - 1]++;
        else {
            dig[0] = 1;
            n = 1;
            dec.point++;
        }
    }
    dec.n = (unsigned short)n;
}

/* The decimal digits of k, at least two, written before end; answers where they begin. */
static char *exponent(char *end, int k)
{
    int min = 2;

    while (k || min > 0) {
        *--end = (char)('0' + k % 10);
        k /= 10;
        min--;
    }
    return end;
}

void __mica_format_float(int c, unsigned flags, int width, int prec, __mica_va_list *ap, int ldbl, __mica_put_n *put_n)
{
    union __mica_dbits v;
    unsigned long long m;
    /* The sign or nothing, the conversion's letter in lowercase, and the exponent's text (with its
       letter and sign) at ts, ending at te - 1. */
    char sign, letter = (char)(c | 32);
    char tail[8], *te = tail + sizeof tail, *ts = te;
    const char *hex = c == 'A' ? "0123456789ABCDEF" : "0123456789abcdef";
    int field, e, len, pad, pre = 0, dot, x, i, k, from, to, lead, n, point;
    int finite;

    if (ldbl)
        v.d = (double)va_arg(*ap, long double);
    else
        v.d = va_arg(*ap, double);
    sign = v.b[7] & 0x80 ? '-' : flags & __MICA_PLUS ? '+' : flags & __MICA_SPACE ? ' ' : 0;
    field = __MICA_DFIELD(v.u);
    m = v.u & __MICA_DFRAC;
    finite = field != 0x7FF;
    n = point = 0;
    if (!finite) {
        /* inf or nan, in the conversion's case; 0 pads with spaces. */
        len = 3;
        dot = 0;
        prec = 0;
    } else if (letter == 'a') {
        /* 0xh.hhhp±d: a normal value's leading digit is 1, a subnormal is normalized to one, and zero is
           0. Rounding at the precision's last digit may make the leading digit 2. */
        x = 0;
        lead = field || m;
        if (field)
            x = field - 1023;
        else if (m) {
            x = -1022;
            while (!(m & __MICA_DHIDDEN)) {
                m += m;
                x--;
            }
            m &= __MICA_DFRAC;
        }
        if (prec < 0) {
            prec = 13;
            while (prec && !((m >> (4 * (13 - prec))) & 15))
                prec--;
        } else if (prec < 13) {
            int drop = 4 * (13 - prec);
            unsigned long long all = (unsigned long long)lead << 52 | m;
            unsigned long long half = 1ull << (drop - 1);
            unsigned long long rest = all & (half + half - 1);

            all >>= drop;
            if (rest > half || (rest == half && (all & 1)))
                all++;
            lead = (int)(all >> (4 * prec));
            m = (all << drop) & __MICA_DFRAC;
        }
        *--ts = '\0';
        ts = exponent(te - 1, x < 0 ? -x : x);
        if (ts[0] == '0' && ts[1])
            ts++;
        *--ts = x < 0 ? '-' : '+';
        *--ts = (char)(c - 'a' + 'p');
        pre = 2;
        dot = prec || flags & __MICA_ALT;
        len = 1 + dot + prec + (int)(te - 1 - ts);
    } else {
        if (prec < 0)
            prec = 6;
        dec.n = 0;
        dec.point = 1;
        if (field || m) {
            m = __mica_unpack(v.u, &e);
            expand(m, e);
        }
        if (letter == 'g') {
            /* The precision is the significant digits P (0 is 1); the e style's exponent X after rounding
               to them chooses: f with P - 1 - X decimals when P > X >= -4, else e with P - 1. Without
               #, the fraction's trailing zeros go, and a point with nothing after it. */
            k = prec ? prec : 1;
            round_to(k);
            x = dec.n ? dec.point - 1 : 0;
            if (k > x && x >= -4) {
                letter = 'f';
                prec = k - 1 - x;
            } else {
                letter = 'e';
                prec = k - 1;
            }
            if (!(flags & __MICA_ALT)) {
                i = dec.n;
                while (i && !dig[i - 1])
                    i--;
                i -= letter == 'f' ? dec.point : 1;
                if (prec > i)
                    prec = i > 0 ? i : 0;
            }
        } else
            round_to(letter == 'f' ? dec.point + prec : prec + 1);
        n = dec.n;
        point = dec.point;
        for (i = 0; i < n; i++)
            dig[i] += '0';
        dot = prec || flags & __MICA_ALT;
        if (letter == 'f')
            len = (point > 0 ? point : 1) + dot + prec;
        else {
            x = n ? point - 1 : 0;
            *--ts = '\0';
            ts = exponent(te - 1, x < 0 ? -x : x);
            *--ts = x < 0 ? '-' : '+';
            *--ts = c < 'a' ? 'E' : 'e';
            len = 1 + dot + prec + (int)(te - 1 - ts);
        }
    }

    len += pre + (sign != 0);
    pad = width - len;
    if (!(flags & __MICA_LEFT) && (!(flags & __MICA_ZERO) || !finite)) {
        put_n(" ", pad, 0);
        pad = 0;
    }
    if (sign)
        put_n(&sign, 1, 1);
    if (pre)
        put_n(c == 'A' ? "0X" : "0x", 2, 1);
    if (!(flags & __MICA_LEFT)) {
        put_n("0", pad, 0);
        pad = 0;
    }

    if (!finite)
        put_n(m ? (c < 'a' ? "NAN" : "nan") : (c < 'a' ? "INF" : "inf"), 3, 1);
    else if (pre) {
        put_n(&hex[lead], 1, 1);
        put_n(".", dot, 1);
        for (i = 1; i <= prec; i++)
            put_n(&hex[i > 13 ? 0 : (int)(m >> (4 * (13 - i))) & 15], 1, 1);
        put_n(ts, (int)(te - 1 - ts), 1);
    } else if (letter == 'f') {
        /* The integer digits, then the fraction's: zeros down to the first digit, the digits, zeros. */
        if (point > 0) {
            k = point < n ? point : n;
            put_n((const char *)dig, k, 1);
            put_n("0", point - k, 0);
        } else
            put_n("0", 1, 0);
        put_n(".", dot, 1);
        lead = point < 0 ? -point : 0;
        if (lead > prec)
            lead = prec;
        put_n("0", lead, 0);
        from = point > 0 ? point : 0;
        to = n < point + prec ? n : point + prec;
        k = to > from ? to - from : 0;
        put_n((const char *)dig + from, k, 1);
        put_n("0", prec - lead - k, 0);
    } else {
        put_n(n ? (const char *)dig : "0", 1, 1);
        put_n(".", dot, 1);
        k = n - 1 < prec ? n - 1 : prec;
        if (k < 0)
            k = 0;
        put_n((const char *)dig + 1, k, 1);
        put_n("0", prec - k, 0);
        put_n(ts, (int)(te - 1 - ts), 1);
    }
    put_n(" ", pad, 0);
}
