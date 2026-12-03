/* __mica_time_names: the "C" locale's names of the days and the months (C99 §7.23.3.5p7), which
   asctime and strftime print: the days by tm_wday first, then the months by 7 + tm_mon. */
#include "__time.h"

const char *const __mica_time_names[19] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};
