/* Date and time (C99 §7.23, docs/libc.md § Time). The one time zone is UTC: localtime is gmtime and
   mktime reads its structure as UTC. Each function is its own member of libc.b8a. */
#ifndef _TIME_H
#define _TIME_H

#include <@CONFIG_HEADER@>

#ifndef __MICA_SIZE_T
#define __MICA_SIZE_T
typedef @SIZE_TYPE@ size_t;
#endif

#define NULL ((void *)0)

/* clock's ticks a second: milliseconds, 300 of Bitty8's nominal cycles each. */
#define CLOCKS_PER_SEC 1000

/* Processor time in CLOCKS_PER_SEC ticks, wrapping after about 49.7 days. */
typedef unsigned long clock_t;

/* Seconds since 1970-01-01 00:00:00 UTC, leap seconds not counted. */
typedef long long time_t;

struct tm {
    int tm_sec;
    int tm_min;
    int tm_hour;
    int tm_mday;
    int tm_mon;
    int tm_year;
    int tm_wday;
    int tm_yday;
    int tm_isdst;
};

clock_t clock(void);
double difftime(time_t time1, time_t time0);
time_t mktime(struct tm *timeptr);
time_t time(time_t *timer);
char *asctime(const struct tm *timeptr);
char *ctime(const time_t *timer);
struct tm *gmtime(const time_t *timer);
struct tm *localtime(const time_t *timer);
size_t strftime(char *restrict s, size_t maxsize, const char *restrict format,
                const struct tm *restrict timeptr);

#endif
