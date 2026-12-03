/* clock: the processor time the program has used, in CLOCKS_PER_SEC ticks (C99 §7.23.2.1): the
   target's cycles since reset (_clock) over the cycles in a tick, the count wrapping with clock_t;
   -1 where the target counts no cycles. On Bitty8 a tick is 300,000 / 1000 = 300 cycles, exactly. */
#include "__port.h"
#include <time.h>

clock_t clock(void)
{
    unsigned long long c = _clock();

    if (c == (unsigned long long)-1)
        return (clock_t)-1;
    return (clock_t)(c / (__MICA_CYCLES_PER_SECOND / CLOCKS_PER_SEC));
}
