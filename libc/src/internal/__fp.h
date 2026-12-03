/* What the library's floating-point members share (docs/libc.md § Floating point). A double is
   binary64 and a float binary32 (docs/abi.md § Data types); each is handled here as its bits. Built
   for -mdouble=32 (__SIZEOF_DOUBLE__ 4) the library has no binary64 at all: every member that would
   read a double's bits as binary64's is left out, and the decimal conversions read and write
   binary32 alone (docs/libc.md § The 32-bit double). */
#ifndef __MICA_FP_INTERNAL_H
#define __MICA_FP_INTERNAL_H

/* A double and its bits, little-endian, so b[7] holds the sign and the exponent's top bits. */
union __mica_dbits {
    double d;
    unsigned long long u;
    unsigned char b[8];
};

/* A float and its bits. */
union __mica_fbits {
    float f;
    unsigned long u;
    unsigned char b[4];
};

#define __MICA_DSIGN 0x8000000000000000ull
#define __MICA_DEXP 0x7FF0000000000000ull
#define __MICA_DFRAC 0x000FFFFFFFFFFFFFull
#define __MICA_DHIDDEN 0x0010000000000000ull
/* The canonical quiet NaN the runtime makes (docs/runtime.md § Soft float algorithms). */
#define __MICA_DNAN 0x7FF8000000000000ull

#define __MICA_FSIGN 0x80000000ul
#define __MICA_FEXP 0x7F800000ul
#define __MICA_FNAN 0x7FC00000ul

/* The biased exponent field of the double with bits u, 0 to 2047. */
#define __MICA_DFIELD(u) ((int)((u) >> 52) & 0x7FF)

/* The value q · 2^e, made negative when neg, rounded once to the nearest binary64 (binary32 when
   single), ties to even, into the subnormals, and answered as its bits (a float's in the low 32).
   errno is ERANGE when the result overflows to an infinity, or when it is subnormal or zero and not
   exact (docs/libc.md § Range errors). q is 0 for a zero. */
unsigned long long __mica_pack(unsigned long long q, int e, int neg, int single);

/* The magnitude of a finite nonzero double with bits u as m · 2^e, m with bit 52 set: subnormals are
   normalized. */
unsigned long long __mica_unpack(unsigned long long u, int *e);

/* The shared work area of the decimal conversions: printf's digits and strtod's big integers, never
   wanted at once (docs/libc.md § Floating conversions, § strtod), and where in it printf's base-10000
   limbs lie, past any integer's digits. A binary64 has at most 767 significant digits and strtod's two
   integers 392 bytes each. With a binary32 double (-mdouble=32) every format the library reads or
   writes is binary32: at most 112 significant digits and twelve in hand, the limbs (ten at most) past
   an integer's 39 digits, and two integers of at most 57 bytes (docs/libc.md § The 32-bit double). */
#if __SIZEOF_DOUBLE__ == 4
#define __MICA_FPWORK 128
#define __MICA_LIMBS 64
#else
#define __MICA_FPWORK 784
#define __MICA_LIMBS 400
#endif
extern unsigned char __mica_fpwork[__MICA_FPWORK];

/* A decimal expansion in progress (__mica_format_float), and the integer it may start as. Pointers and
   shorts only, so the fields lie at the same offsets whatever the width of int, as a port's assembly
   __mica_halve12 and __mica_quadruple read them (docs/libc.md § Porting): the digits at[0..n), one a
   byte, of the value 0.d0 d1 d2 … × 10^point, and an integer in base-10000 limbs limb[0..limbs), the
   lowest first. */
struct __mica_dec {
    unsigned char *at;
    unsigned short n;
    short point;
    unsigned short *limb;
    unsigned short limbs;
};

/* The value divided by 2^12, in place, leading zeros dropped, twelve bytes past the digits used
   (__mica_halve12.c). */
void __mica_halve12(struct __mica_dec *s);

/* The integer in limbs times 4 (__mica_quadruple.c). */
void __mica_quadruple(struct __mica_dec *s);

/* A big unsigned integer (__mica_strtod): len bytes at at, the least significant first. A pointer and a
   short, at the same offsets whatever the width of int, as a port's assembly __mica_big_* read them. */
struct __mica_big {
    unsigned char *at;
    unsigned short len;
};

/* n = 10·n + d, d below 10; n = 125·n; a = a - b, a at least b, a's length untrimmed; n halved, its
   length untrimmed (__mica_big_mul10.c, __mica_big_mul125.c, __mica_big_sub.c, __mica_big_half.c). */
void __mica_big_mul10(struct __mica_big *n, unsigned d);
void __mica_big_mul125(struct __mica_big *n);
void __mica_big_sub(struct __mica_big *a, const struct __mica_big *b);
void __mica_big_half(struct __mica_big *n);

/* strtod's number read one character at a time (__mica_strtod.c), as strtod and the scanf family's
   floating conversions both read it: __mica_fpbegin starts a decimal, or a hexadecimal when is_hex (its
   0x already read); __mica_fpdigit takes c, a digit of that base or the point, answering 0 — taking
   nothing — for any other character or a second point; __mica_fpend answers the bits of the double
   (single: of the float, in the low 32) the digits taken times 10^k (2^k for a hexadecimal) make,
   negated when neg, rounded once, with ERANGE as strtod sets it; a decimal must have taken a digit.
   The state is static: one number at a time. __mica_fpspecial answers the bits of a zero (kind 0),
   an infinity (1) or the canonical NaN (2), negative when neg. */
void __mica_fpbegin(int is_hex);
int __mica_fpdigit(int c);
unsigned long long __mica_fpend(long k, int neg, int single);
unsigned long long __mica_fpspecial(int kind, int neg, int single);

#endif
