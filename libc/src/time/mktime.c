/* mktime: the calendar time of *timeptr read as UTC, its fields normalized (C99 §7.23.2.3). Each field
   may lie outside its range, negative ones too: a 13th month is January of the next year, a 0th day
   the last of the month before, a 60th second the first of the next minute. tm_wday and tm_yday are
   not read, nor is tm_isdst, UTC having no daylight saving time. On success every field is set as
   gmtime would set it, tm_isdst 0, and the time is answered; when the normalized year does not fit
   tm_year's int, -1, with *timeptr untouched. With a 64-bit time_t no sum of int fields overflows. */
#include "__time.h"

time_t mktime(struct tm *timeptr)
{
    long long year = timeptr->tm_year + 1900LL + timeptr->tm_mon / 12, era, days;
    int mon = timeptr->tm_mon % 12, mp;
    long yoe;
    time_t t;
    struct tm n;

    if (mon < 0) {
        mon += 12;
        year--;
    }
    /* The year from March (__mica_tm.c), January and February ending the one before. */
    if (mon < 2)
        year--;
    mp = mon < 2 ? mon + 10 : mon - 2;
    era = year / 400;
    yoe = (long)(year % 400);
    if (yoe < 0) {
        yoe += 400;
        era--;
    }
    days = era * 146097 + 365 * yoe + yoe / 4 - yoe / 100 + (153 * mp + 2) / 5 - 719468 + (timeptr->tm_mday - 1LL);
    t = days * 86400 + timeptr->tm_hour * 3600LL + timeptr->tm_min * 60LL + timeptr->tm_sec;
    if (__mica_tm(t, &n))
        return -1;
    *timeptr = n;
    return t;
}
