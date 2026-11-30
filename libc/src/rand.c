/* rand and srand (C99 §7.20.2): a linear congruential generator over 16 bits of state,
   next = next * 25173 + 13849 (mod 65536), which has the full period of 65536 (docs/libc.md
   § Pseudo-random numbers). rand answers the top 15 bits, 0 to RAND_MAX; the state starts as if
   srand(1) had been called. The state is an unsigned short, so the sequence is the same whatever
   the width of int (-mint32). */
#include <stdlib.h>

unsigned short __rand_next = 1;

int rand(void)
{
    __rand_next = __rand_next * 25173u + 13849u;
    return (int)(__rand_next >> 1);
}
