/* __mica_halve12: the inner loop of __mica_format_float's exact decimal expansion (docs/libc.md
   § Floating conversions): s's value, 0.at × 10^point, divided by 2^12 in place. A port may supply its
   own member of this name (docs/libc.md § Porting); Bitty8's is assembly, which costs the same at
   either width of int.

   Twelve zeros are put after the digits, so the remainder's twelve digits come out of the same loop:
   each step is t = 10·r + d, the quotient digit t >> 12 and the new remainder t & 0xFFF, which keeps t
   within 16 bits. A digit is below 4096 / 1000, so the quotient's first three digits are zeros and
   each one written lies at least three bytes behind the digit being read: the work is done in place.
   Leading zeros are dropped, moving the point down; the trailing ones are left for the caller. */
#include "__fp.h"

void __mica_halve12(struct __mica_dec *s)
{
    unsigned char *in = s->at, *out = s->at, *end = s->at + s->n;
    unsigned r = 0, t;
    unsigned short dropped = 0;
    int i;

    for (i = 0; i < 12; i++)
        *end++ = 0;
    while (in != end) {
        t = 10 * r + *in++;
        r = t & 0xFFF;
        t >>= 12;
        if (t || out != s->at)
            *out++ = (unsigned char)t;
        else
            dropped++;
    }
    s->n = (unsigned short)(out - s->at);
    s->point = (short)(s->point - dropped);
}
