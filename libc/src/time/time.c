/* time: the calendar time, seconds since 1970-01-01 00:00:00 UTC, from the target's _time, also
   stored in *timer when timer is not NULL; -1 where the target has no clock (C99 §7.23.2.4). */
#include "__port.h"
#include <time.h>

time_t time(time_t *timer)
{
    time_t t = _time();

    if (timer)
        *timer = t;
    return t;
}
