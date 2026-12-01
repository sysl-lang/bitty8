/* __b8_fpwork: the work area of the decimal conversions — __b8_format_float's digits, __b8_strtod's big
   integers — in the program's .bss only when one of them is linked (docs/libc.md § Floating
   conversions). */
#include "__fp.h"

unsigned char __b8_fpwork[__B8_FPWORK];
