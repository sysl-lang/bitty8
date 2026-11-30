/* Variable arguments (C99 §7.15; docs/abi.md § Calls, docs/libc.md). A va_list is a char pointer
   into the caller's argument area, and the macros are the compiler's builtins (docs/cc.md). */
#ifndef _STDARG_H
#define _STDARG_H

typedef char *va_list;

#define va_start(ap, last) __builtin_va_start(ap, last)
#define va_arg(ap, type) __builtin_va_arg(ap, type)
#define va_end(ap) __builtin_va_end(ap)
#define va_copy(dest, src) __builtin_va_copy(dest, src)

#endif
