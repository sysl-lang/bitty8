/* __mica_quadruple: the other inner loop of __mica_format_float's exact decimal expansion
   (docs/libc.md § Floating conversions): s's integer in base-10000 limbs, the lowest first, times 4. A
   port may supply its own member of this name (docs/libc.md § Porting); Bitty8's is assembly.

   Each limb becomes 4·limb + c, c the carry from the one below, at most 3, so every value is below
   40000 and fits 16 bits; a carry out of the top limb is a new limb. */
#include "__fp.h"

void __mica_quadruple(struct __mica_dec *s)
{
    unsigned short *p = s->limb, *end = s->limb + s->limbs;
    unsigned v, c = 0;

    for (; p != end; p++) {
        v = 4 * *p + c;
        c = v / 10000;
        *p = (unsigned short)(v % 10000);
    }
    if (c) {
        *p = (unsigned short)c;
        s->limbs++;
    }
}
