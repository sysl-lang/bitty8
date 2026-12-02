/* __mica_fpwork: the work area of the decimal conversions — __mica_format_float's digits, __mica_strtod's big
   integers — in the program's .bss only when one of them is linked (docs/libc.md § Floating
   conversions). */
#include "__fp.h"

unsigned char __mica_fpwork[__MICA_FPWORK];
