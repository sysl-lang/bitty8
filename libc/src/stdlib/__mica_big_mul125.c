/* __mica_big_mul125: n = 125·n, an inner loop of __mica_strtod's big-integer arithmetic (docs/libc.md
   § strtod). n's bytes are the least significant first; each becomes 125b + the carry, at most 32 000,
   whose high byte is the next carry, and a carry out of the top is a new byte. A port may supply its
   own member of this name (docs/libc.md § Porting); Bitty8's is assembly. */
#include "__fp.h"

void __mica_big_mul125(struct __mica_big *n)
{
    unsigned char *p = n->at, *end = n->at + n->len;
    unsigned v, c = 0;

    for (; p != end; p++) {
        v = 125 * *p + c;
        *p = (unsigned char)v;
        c = v >> 8;
    }
    if (c) {
        *p = (unsigned char)c;
        n->len++;
    }
}
