/* gmtime: the broken-down UTC time of *timer, in a static structure that localtime shares and each
   call overwrites (C99 §7.23.3.3, §7.23.3p1); NULL when the year does not fit tm_year's int. */
#include "__time.h"

static struct tm tm;

struct tm *gmtime(const time_t *timer)
{
    return __mica_tm(*timer, &tm) ? NULL : &tm;
}
