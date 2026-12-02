/* __mica_big_half: n halved, the bit shifted out dropped, an inner loop of __mica_strtod's long
   division (docs/libc.md § strtod). The bytes are the least significant first; each from the top down
   takes the low bit of the one above as its top bit. n's length is left for the caller to trim. A port
   may supply its own member of this name (docs/libc.md § Porting); Bitty8's is assembly. */
#include "__fp.h"

void __mica_big_half(struct __mica_big *n)
{
    unsigned char *p = n->at + n->len;
    unsigned b, carry = 0;

    while (p != n->at) {
        b = *--p;
        *p = (unsigned char)(b >> 1 | carry);
        carry = (b & 1) << 7;
    }
}
