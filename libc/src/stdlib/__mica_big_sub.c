/* __mica_big_sub: a = a - b, a being at least b, an inner loop of __mica_strtod's long division
   (docs/libc.md § strtod). The bytes are the least significant first; b's are taken from a's with the
   borrow, which is then carried into a's higher bytes. a's length is left for the caller to trim. A
   port may supply its own member of this name (docs/libc.md § Porting); Bitty8's is assembly. */
#include "__fp.h"

void __mica_big_sub(struct __mica_big *a, const struct __mica_big *b)
{
    unsigned char *p = a->at;
    const unsigned char *q = b->at, *end = b->at + b->len;
    unsigned x, y, borrow = 0;

    for (; q != end; p++, q++) {
        x = *p;
        y = *q + borrow;
        borrow = x < y;
        *p = (unsigned char)(x - y);
    }
    while (borrow) {
        borrow = *p == 0;
        *p = (unsigned char)(*p - 1);
        p++;
    }
}
