/* What the library's floating-point members share (docs/libc.md § Floating point). A double is
   binary64 and a float binary32 (docs/abi.md § Data types); each is handled here as its bits. */
#ifndef __B8_FP_INTERNAL_H
#define __B8_FP_INTERNAL_H

/* A double and its bits, little-endian, so b[7] holds the sign and the exponent's top bits. */
union __b8_dbits {
    double d;
    unsigned long long u;
    unsigned char b[8];
};

/* A float and its bits. */
union __b8_fbits {
    float f;
    unsigned long u;
    unsigned char b[4];
};

#define __B8_DSIGN 0x8000000000000000ull
#define __B8_DEXP 0x7FF0000000000000ull
#define __B8_DFRAC 0x000FFFFFFFFFFFFFull
#define __B8_DHIDDEN 0x0010000000000000ull
/* The canonical quiet NaN the runtime makes (docs/runtime.md § Soft float algorithms). */
#define __B8_DNAN 0x7FF8000000000000ull

#define __B8_FSIGN 0x80000000ul
#define __B8_FEXP 0x7F800000ul
#define __B8_FNAN 0x7FC00000ul

/* The biased exponent field of the double with bits u, 0 to 2047. */
#define __B8_DFIELD(u) ((int)((u) >> 52) & 0x7FF)

/* The value q · 2^e, made negative when neg, rounded once to the nearest binary64 (binary32 when
   single), ties to even, into the subnormals, and answered as its bits (a float's in the low 32).
   errno is ERANGE when the result overflows to an infinity, or when it is subnormal or zero and not
   exact (docs/libc.md § Range errors). q is 0 for a zero. */
unsigned long long __b8_pack(unsigned long long q, int e, int neg, int single);

/* The magnitude of a finite nonzero double with bits u as m · 2^e, m with bit 52 set: subnormals are
   normalized. */
unsigned long long __b8_unpack(unsigned long long u, int *e);

/* The shared work area of the decimal conversions: printf's digits and strtod's big integers, never
   wanted at once (docs/libc.md § Floating conversions, § strtod). */
#define __B8_FPWORK 784
extern unsigned char __b8_fpwork[__B8_FPWORK];

/* A decimal expansion in progress (__b8_format_float), and the integer it may start as. Pointers and
   shorts only, so the fields lie at the same offsets whatever the width of int, as the assembly
   members __b8_halve12 and __b8_quadruple read them: the digits at[0..n), one a byte, of the value 0.d0 d1 d2 … × 10^point, and an integer
   in base-10000 limbs limb[0..limbs), the lowest first. */
struct __b8_dec {
    unsigned char *at;
    unsigned short n;
    short point;
    unsigned short *limb;
    unsigned short limbs;
};

/* The value divided by 2^12, in place, leading zeros dropped (__b8_halve12.s). */
void __b8_halve12(struct __b8_dec *s);

/* The integer in limbs times 4 (__b8_quadruple.s). */
void __b8_quadruple(struct __b8_dec *s);

/* A big unsigned integer (__b8_strtod): len bytes at at, the least significant first. A pointer and a
   short, at the same offsets whatever the width of int, as the assembly members __b8_big_* read
   them. */
struct __b8_big {
    unsigned char *at;
    unsigned short len;
};

/* n = 10·n + d, d below 10; n = 125·n; a = a - b, a at least b, a's length untrimmed; n halved, its
   length untrimmed (__b8_big_mul10.s, __b8_big_mul125.s, __b8_big_sub.s, __b8_big_half.s). */
void __b8_big_mul10(struct __b8_big *n, unsigned d);
void __b8_big_mul125(struct __b8_big *n);
void __b8_big_sub(struct __b8_big *a, const struct __b8_big *b);
void __b8_big_half(struct __b8_big *n);

#endif
