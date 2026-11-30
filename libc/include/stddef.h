/* The common definitions of the Bitty8 C ABI (docs/abi.md, docs/libc.md). size_t and ptrdiff_t are
   the types the compiler predefines as __SIZE_TYPE__ and __PTRDIFF_TYPE__, a pointer wide: unsigned
   int and int, or unsigned short and short with a 32-bit int (-mint32). */
#ifndef _STDDEF_H
#define _STDDEF_H

#ifndef __B8_SIZE_T
#define __B8_SIZE_T
typedef __SIZE_TYPE__ size_t;
#endif

typedef __PTRDIFF_TYPE__ ptrdiff_t;

#define NULL ((void *)0)

#define offsetof(type, member) __builtin_offsetof(type, member)

#endif
