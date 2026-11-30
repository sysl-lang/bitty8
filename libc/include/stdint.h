/* The fixed-width integer types of the Bitty8 C ABI (docs/abi.md) and their limits: int is 16 bits
   and long 32. */
#ifndef _STDINT_H
#define _STDINT_H

typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int16_t;
typedef unsigned int uint16_t;
typedef long int32_t;
typedef unsigned long uint32_t;
typedef int intptr_t;
typedef unsigned int uintptr_t;

#define INT8_MIN (-128)
#define INT8_MAX 127
#define UINT8_MAX 255
#define INT16_MIN (-32767 - 1)
#define INT16_MAX 32767
#define UINT16_MAX 0xFFFFu
#define INT32_MIN (-2147483647L - 1)
#define INT32_MAX 2147483647L
#define UINT32_MAX 0xFFFFFFFFuL

#define INTPTR_MIN (-32767 - 1)
#define INTPTR_MAX 32767
#define UINTPTR_MAX 0xFFFFu
#define PTRDIFF_MIN (-32767 - 1)
#define PTRDIFF_MAX 32767
#define SIZE_MAX 0xFFFFu

#endif
