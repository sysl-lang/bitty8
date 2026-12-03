/* __mica_scan_hook: the address of __mica_scan_float, the scanf family's floating conversions, for
   __mica_scan to call through (docs/libc.md § Formatted input). This is the portable definition, an
   ordinary reference, so a program that links __mica_scan links the floating conversions too. A port
   whose linker has weak imports supplies its own member of this name holding a weak reference
   instead, which leaves them out of a program that reads no floating value (docs/libc.md § Porting);
   Bitty8's is __mica_scan_hook.s. */
#include "__stdio.h"

int (*const __mica_scan_hook)(struct __mica_scan *, int, void *) = __mica_scan_float;
