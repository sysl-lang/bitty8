/* difftime: time1 - time0 in seconds as a double (C99 §7.23.2.2). The difference is taken unsigned,
   the smaller from the larger, so it cannot overflow, and converted once, so it is rounded once. */
#include <time.h>

double difftime(time_t time1, time_t time0)
{
    if (time1 >= time0)
        return (double)((unsigned long long)time1 - (unsigned long long)time0);
    return -(double)((unsigned long long)time0 - (unsigned long long)time1);
}
