/* ctime: asctime(localtime(timer)) (C99 §7.23.3.2); NULL where localtime answers NULL. */
#include <time.h>

char *ctime(const time_t *timer)
{
    struct tm *tm = localtime(timer);

    return tm ? asctime(tm) : NULL;
}
