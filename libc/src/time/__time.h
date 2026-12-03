/* What time.h's members share (docs/libc.md § Time): the broken-down UTC time of a time_t, and the
   "C" locale's names of the days and months, the abbreviations being their first three letters
   (C99 §7.23.3.5p7). */
#ifndef __MICA_TIME_H
#define __MICA_TIME_H

#include <time.h>

/* Fills *tm with the UTC time t, tm_isdst 0, and answers 0; answers -1, *tm untouched, when the year
   does not fit tm_year's int. */
int __mica_tm(time_t t, struct tm *tm);

/* "Sunday" to "Saturday" by tm_wday, then "January" to "December" by 7 + tm_mon. */
extern const char *const __mica_time_names[19];

#endif
