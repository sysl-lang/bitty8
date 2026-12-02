/* __mica_float_hook: the address of __mica_format_float, the formatter of the printf family's floating
   conversions, for __format to call through (docs/libc.md § Floating conversions). This is the
   portable definition, an ordinary reference, so a program that links __format links the formatter
   too. A port whose linker has weak imports supplies its own member of this name holding a weak
   reference instead, which leaves the formatter out of a program that prints no floating value
   (docs/libc.md § Porting); Bitty8's is __mica_float_hook.s. */
#include "__stdio.h"

void (*const __mica_float_hook)(int, unsigned, int, int, __mica_va_list *, int, __mica_put_n *) = __mica_format_float;
