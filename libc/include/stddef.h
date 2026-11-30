/* The common definitions of the Bitty8 C ABI (docs/abi.md, docs/libc.md). */
#ifndef _STDDEF_H
#define _STDDEF_H

#ifndef __B8_SIZE_T
#define __B8_SIZE_T
typedef unsigned int size_t;
#endif

typedef int ptrdiff_t;

#define NULL ((void *)0)

#define offsetof(type, member) ((size_t)&((type *)0)->member)

#endif
