/* The fixed-width integer types of the Bitty8 C ABI (docs/abi.md) and their limits. There are no
   32-bit types: the compiler has no long yet (docs/libc.md). */
#ifndef _STDINT_H
#define _STDINT_H

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int16_t;
typedef unsigned int uint16_t;
typedef int intptr_t;
typedef unsigned int uintptr_t;

#define INT8_MIN (-128)
#define INT8_MAX 127
#define UINT8_MAX 255
#define INT16_MIN (-32767 - 1)
#define INT16_MAX 32767
#define UINT16_MAX 0xFFFFu

#define INTPTR_MIN (-32767 - 1)
#define INTPTR_MAX 32767
#define UINTPTR_MAX 0xFFFFu
#define PTRDIFF_MIN (-32767 - 1)
#define PTRDIFF_MAX 32767
#define SIZE_MAX 0xFFFFu

#endif
