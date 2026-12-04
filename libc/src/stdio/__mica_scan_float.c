/* __mica_scan_float: the scanf family's floating conversions a A e E f F g G (C99 §7.19.6.2p12,
   docs/libc.md § Formatted input), and compiled again with __MICA_WIDE_BUILD defined,
   __mica_wscan_float, the wscanf family's (§7.24.2.2p12), which reads wide characters. The input item is the longest prefix of strtod's subject sequence
   the field allows, read with one character of look-ahead: an optional sign, then inf or infinity, nan
   with an optional (n-char-sequence), or a decimal or 0x hexadecimal significand with an optional
   exponent. Its digits go to strtod's own core one at a time (__mica_fpdigit), so the value is
   rounded once and exactly as strtod rounds it — for a float, from the digits themselves. An item that
   only begins a number ("-", ".", "0x", "1e+", "infin", "nan(a") is a matching failure. */
#include "__fp.h"
#include "__stdio.h"

/* Whether the next characters of in are the rest of the lowercase word w, in either case; the first
   that is not stays unread. */
static int rest(__MICA_SCAN *in, const char *w)
{
    int c;

    for (; *w; w++)
        if (((c = __MICA_SCAN_GET(in)) | 32) != *w) {
            __MICA_SCAN_UNGET(in, c);
            return 0;
        }
    return 1;
}

int __MICA_SCAN_FLOAT(__MICA_SCAN *in, int mod, void *p)
{
    unsigned long long v;
    long k = 0;
    int single = !mod || sizeof(double) == 4;
    int neg = 0, any = 0, hex = 0, eneg = 0, kind = 0, c = __MICA_SCAN_GET(in);

    if (c == '+' || c == '-') {
        neg = c == '-';
        c = __MICA_SCAN_GET(in);
    }
    if ((c | 32) == 'i') {
        if (!rest(in, "nf"))
            return 0;
        c = __MICA_SCAN_GET(in);
        if ((c | 32) == 'i') {
            if (!rest(in, "nity"))
                return 0;
        } else
            __MICA_SCAN_UNGET(in, c);
        kind = 1;
    } else if ((c | 32) == 'n') {
        if (!rest(in, "an"))
            return 0;
        c = __MICA_SCAN_GET(in);
        if (c == '(') {
            while ((c = __MICA_SCAN_GET(in)) == '_' || (c >= '0' && c <= '9') || ((c | 32) >= 'a' && (c | 32) <= 'z'))
                ;
            if (c != ')') {
                __MICA_SCAN_UNGET(in, c);
                return 0;
            }
        } else
            __MICA_SCAN_UNGET(in, c);
        kind = 2;
    } else {
        if (c == '0') {
            any = 1;
            c = __MICA_SCAN_GET(in);
            if ((c | 32) == 'x') {
                hex = 1;
                any = 0;
                c = __MICA_SCAN_GET(in);
            }
        }
        __mica_fpbegin(hex);
        for (; __mica_fpdigit(c); c = __MICA_SCAN_GET(in))
            any |= c != '.';
        if (!any) {
            __MICA_SCAN_UNGET(in, c);
            return 0;
        }
        if ((c | 32) == (hex ? 'p' : 'e')) {
            c = __MICA_SCAN_GET(in);
            if (c == '+' || c == '-') {
                eneg = c == '-';
                c = __MICA_SCAN_GET(in);
            }
            if (c < '0' || c > '9') {
                __MICA_SCAN_UNGET(in, c);
                return 0;
            }
            /* Held within 100000, as strtod holds it. */
            for (; c >= '0' && c <= '9'; c = __MICA_SCAN_GET(in))
                if (k < 100000)
                    k = k * 10 + (c - '0');
        }
        __MICA_SCAN_UNGET(in, c);
    }
    if (p) {
        v = kind ? __mica_fpspecial(kind, neg, single) : __mica_fpend(eneg ? -k : k, neg, single);
        if (single)
            *(unsigned long *)p = (unsigned long)v;
        else
            *(unsigned long long *)p = v;
    }
    return 1;
}
