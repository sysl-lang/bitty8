/* localtime: the local time of *timer (C99 §7.23.3.4). The one time zone is UTC, so it is gmtime's
   answer, in gmtime's structure. */
#include <time.h>

struct tm *localtime(const time_t *timer)
{
    return gmtime(timer);
}
