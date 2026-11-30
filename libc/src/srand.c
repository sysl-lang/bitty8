/* srand: start rand's sequence again from seed (C99 §7.20.2.2); the state is rand's. */
#include <stdlib.h>

extern unsigned int __rand_next;

void srand(unsigned int seed)
{
    __rand_next = seed;
}
