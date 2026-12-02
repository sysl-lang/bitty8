/* __mica_big_mul10: n = 10·n + d, d below 10, an inner loop of __mica_strtod's big-integer arithmetic
   (docs/libc.md § strtod). n's bytes are the least significant first; each becomes 10b + the carry,
   at most 2559, whose high byte is the next carry, and a carry out of the top is a new byte. A port
   may supply its own member of this name (docs/libc.md § Porting); Bitty8's is assembly. */
#include "__fp.h"

void __mica_big_mul10(struct __mica_big *n, unsigned d)
{
    unsigned char *p = n->at, *end = n->at + n->len;
    unsigned v, c = d;

    for (; p != end; p++) {
        v = 10 * *p + c;
        *p = (unsigned char)v;
        c = v >> 8;
    }
    if (c) {
        *p = (unsigned char)c;
        n->len++;
    }
}
