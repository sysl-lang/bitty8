/* __mica_tm: the broken-down UTC time of t in the proleptic Gregorian calendar, which gmtime,
   localtime and mktime answer (C99 §7.23.3.3, §7.23.2.3; docs/libc.md § Time). Days are counted
   from 0000-03-01 in eras of 400 years, 146097 days each, so that a leap day is the last day of its
   year: the day of the era gives the year of the era, the day of that year the month and day. */
#include <limits.h>
#include "__time.h"

int __mica_tm(time_t t, struct tm *tm)
{
    long long days = t / 86400, era, year;
    long secs = (long)(t % 86400), doe, yoe, doy;
    int mp, wday;

    if (secs < 0) {
        secs += 86400;
        days--;
    }
    /* 1970-01-01 was a Thursday. */
    wday = (int)(days % 7 + 11) % 7;
    days += 719468;
    era = days / 146097;
    doe = (long)(days % 146097);
    if (doe < 0) {
        doe += 146097;
        era--;
    }
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    /* The month from March, 0 to 11. */
    mp = (int)((5 * doy + 2) / 153);
    year = era * 400 + yoe + (mp >= 10) - 1900;
    if (year < INT_MIN || year > INT_MAX)
        return -1;
    tm->tm_year = (int)year;
    tm->tm_mon = mp < 10 ? mp + 2 : mp - 10;
    tm->tm_mday = (int)(doy - (153 * mp + 2) / 5 + 1);
    /* January and February end the March-based year; a year from March counts January's 31 days,
       February's 28 and the leap day of its own year, which is a leap year when yoe is, the era
       starting at a multiple of 400. */
    if (mp >= 10)
        tm->tm_yday = (int)(doy - 306);
    else
        tm->tm_yday = (int)(doy + 59 + (yoe % 4 == 0 && (yoe % 100 != 0 || yoe == 0)));
    tm->tm_wday = wday;
    tm->tm_hour = (int)(secs / 3600);
    tm->tm_min = (int)(secs / 60 % 60);
    tm->tm_sec = (int)(secs % 60);
    tm->tm_isdst = 0;
    return 0;
}
