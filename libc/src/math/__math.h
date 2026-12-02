/* What math.h's transcendental members share (docs/libc.md § Transcendental functions). A value
   carried beyond a double's precision is a pair hi + lo, |lo| at most an ulp of hi; products are
   made exact by splitting each factor into its top 21 bits and the rest, so no fma is needed. */
#ifndef __MICA_MATH_INTERNAL_H
#define __MICA_MATH_INTERNAL_H

#include "__fp.h"

/* hi + lo: a value to some 2^-100 of hi. */
struct __mica_dd {
    double hi;
    double lo;
};

/* s + e = a + b exactly, whatever their sizes (Knuth's two-sum). */
#define __MICA_TWO_SUM(s, e, a, b) do { \
        double __ts_a = (a), __ts_b = (b), __ts_v; \
        (s) = __ts_a + __ts_b; \
        __ts_v = (s) - __ts_a; \
        (e) = (__ts_a - ((s) - __ts_v)) + (__ts_b - __ts_v); \
    } while (0)

/* s + e = a + b exactly when |a| >= |b| or a is 0 (Dekker's fast two-sum). */
#define __MICA_FAST_TWO_SUM(s, e, a, b) do { \
        double __fs_a = (a), __fs_b = (b); \
        (s) = __fs_a + __fs_b; \
        (e) = __fs_b - ((s) - __fs_a); \
    } while (0)

/* h = a with its low 32 bits cleared: the top 21 bits of the significand, so a product of two such
   parts, or of one and the 32 bits left over, is exact. */
#define __MICA_HI21(h, a) do { \
        union __mica_dbits __h_v; \
        __h_v.d = (a); \
        __h_v.b[0] = 0; \
        __h_v.b[1] = 0; \
        __h_v.b[2] = 0; \
        __h_v.b[3] = 0; \
        (h) = __h_v.d; \
    } while (0)

/* a · b to some 2^-72 of it, hi the larger part (__mica_mul_dd.c). */
struct __mica_dd __mica_mul_dd(double a, double b);

/* n / d to some 2^-100 of it; d need not be normalized (__mica_div_dd.c). */
struct __mica_dd __mica_div_dd(struct __mica_dd n, struct __mica_dd d);

/* c[0] + x (c[1] + x (... c[k-1])), by Horner's rule (__mica_poly.c). */
double __mica_poly(double x, const double *c, int k);

/* y · 2^n by the exponent field: y a normal double or 0, and the result normal (__mica_scale2.c). */
double __mica_scale2(double y, int n);

/* y · 2^n rounded once into binary64, subnormals included; ERANGE on overflow, and on a result
   below DBL_MIN that is inexact — always when `inexact`, else when the scaling loses bits
   (__mica_scaled.c). */
double __mica_scaled(double y, int n, int inexact);

/* x, with ERANGE when it is subnormal: the result of a function f(x) = x + O(x^2) or O(x^3), which
   is never exact (__mica_tiny.c). */
double __mica_tiny(double x);

/* exp(hi + lo) = (result) · 2^n for |hi| at most 746, the result in [0.98, 2.03] (__mica_expk.c). */
struct __mica_dd __mica_expk(double hi, double lo, int *n);

/* log(z) where hi + lo = z · 2^m, z in [0.75, 1.5), for a finite hi > 0 (__mica_logk.c). */
struct __mica_dd __mica_logk(double hi, double lo, int *m);

/* log(hi + lo), m · log 2 included (__mica_log_dd.c). */
struct __mica_dd __mica_log_dd(double hi, double lo);

/* x = q · π/2 + r, |r| at most π/4, for a finite |x| > π/4: q mod 4, r as a pair (__mica_rem_pio2.c). */
int __mica_rem_pio2(double x, struct __mica_dd *r);

/* sin and cos of r = rh + rl, |r| at most π/4 (__mica_sin_k.c, __mica_cos_k.c). */
struct __mica_dd __mica_sin_k(double rh, double rl);
struct __mica_dd __mica_cos_k(double rh, double rl);

/* atan(t) for t = th + tl in [0, 1] within 1/32 of j/16, and atan(a) for a > 1 (__mica_atan_k.c). */
struct __mica_dd __mica_atan_k(double th, double tl, int j);
struct __mica_dd __mica_atan_big(double a);

/* asin(s) - s for s^2 = z <= 1/4 (__mica_asin_k.c). */
double __mica_asin_k(double s, double z);

/* sqrt(v) as a pair, v >= 0 (__mica_sqrt_dd.c). */
struct __mica_dd __mica_sqrt_dd(double v);

/* e^a/2 + sign · e^-a/2 for 0.5 <= a < 22, rounded once (__mica_ehalf.c). */
double __mica_ehalf(double a, double sign);

/* log(a + sqrt(a^2 + one)), one ±1, a >= 0 (and a >= 1 for -1) below 2^28 (__mica_log_root.c). */
struct __mica_dd __mica_log_root(double a, double one);

/* erf(a) for 0 <= a < 0.5 as a pair (__mica_erf_small.c); erfc(a) = result · 2^n for 0.5 <= a < 27.3
   (__mica_erfc_core.c). */
struct __mica_dd __mica_erf_small(double a);
struct __mica_dd __mica_erfc_core(double a, int *n);

/* 1/Γ(1 + t) for |t| <= 1/2 (__mica_rgam.c); Γ(x) for -8 < x < 8 not an integer <= 0, signed
   (__mica_gamma_small.c); log Γ(x) for x >= 8 (__mica_lgamma_big.c); log |Γ(x)| for x <= -8 not an integer,
   below 2^52 in magnitude (__mica_lgamma_neg.c); |sin(π x)| for x not an integer below 2^52
   (__mica_sinpi.c). */
struct __mica_dd __mica_rgam(double t);
struct __mica_dd __mica_gamma_small(double x);
struct __mica_dd __mica_lgamma_big(double x);
struct __mica_dd __mica_lgamma_neg(double x);
struct __mica_dd __mica_sinpi(double x);

/* The float functions' own members (docs/libc.md § The float forms): float arithmetic and 32-bit
   integers throughout, nothing of binary64. A value carried beyond a float's precision is a pair
   hi + lo, |lo| at most about an ulp of hi; a product is made exact by splitting each factor into its
   top 12 bits and the rest. */
struct __mica_ff {
    float hi;
    float lo;
};

/* s + e = a + b exactly, whatever their sizes. */
#define __MICA_FTWO_SUM(s, e, a, b) do { \
        float __ts_a = (a), __ts_b = (b), __ts_v; \
        (s) = __ts_a + __ts_b; \
        __ts_v = (s) - __ts_a; \
        (e) = (__ts_a - ((s) - __ts_v)) + (__ts_b - __ts_v); \
    } while (0)

/* s + e = a + b exactly when |a| >= |b| or a is 0. */
#define __MICA_FFAST_TWO_SUM(s, e, a, b) do { \
        float __fs_a = (a), __fs_b = (b); \
        (s) = __fs_a + __fs_b; \
        (e) = __fs_b - ((s) - __fs_a); \
    } while (0)

/* h = a with its low 12 bits cleared: the top 12 bits of the significand, so the product of two such
   parts, or of one and the 12 bits left over, is exact. */
#define __MICA_HI12(h, a) do { \
        union __mica_fbits __h_v; \
        __h_v.f = (a); \
        __h_v.b[0] = 0; \
        __h_v.b[1] &= 0xF0; \
        (h) = __h_v.f; \
    } while (0)

/* The biased exponent field, 0 to 255, of a float held in a union __mica_fbits. */
#define __MICA_FFIELD(v) ((((v).b[3] & 0x7F) << 1) | ((v).b[2] >> 7))

/* a · b exactly as a pair, barring overflow and underflow (__mica_mul_ff.c). */
struct __mica_ff __mica_mul_ff(float a, float b);

/* (nh + nl) / (dh + dl) to some 2^-40 of it, the denominator a pair or dl 0 (__mica_div_ff.c). */
struct __mica_ff __mica_div_ff(float nh, float nl, float dh, float dl);

/* sqrt(vh + vl) as a pair, vh >= 0 (__mica_sqrt_ff.c). */
struct __mica_ff __mica_sqrt_ff(float vh, float vl);

/* The value q · 2^e, made negative when neg, rounded once to the nearest binary32, ties to even, into
   the subnormals; ERANGE when it overflows to an infinity, or when it is subnormal or zero and not
   exact (docs/libc.md § Range errors). q is 0 for a zero (__mica_packf.c). */
float __mica_packf(unsigned long q, int e, int neg);

/* The magnitude of a finite nonzero float as m · 2^e, m with bit 23 set: subnormals are normalized
   (__mica_unpackf.c). */
unsigned long __mica_unpackf(float x, int *e);

/* (hi + lo) · 2^n for a finite nonzero sum, rounded as the pair's value would be; ERANGE on overflow,
   and on a result below FLT_MIN that is inexact — always when `inexact`, else when the scaling loses
   bits (__mica_scaledf.c). */
float __mica_scaledf(float hi, float lo, int n, int inexact);

/* x, with ERANGE when it is subnormal: the result of a function f(x) = x + O(x^2) or O(x^3), never
   exact (__mica_tinyf.c). */
float __mica_tinyf(float x);

/* 0 when y is not an integer (nor finite), 1 when it is an even one, 2 an odd one (__mica_kindf.c). */
int __mica_kindf(float y);

/* x rounded to an integral value by mode, as __mica_integral (__mica_integralf.c). */
float __mica_integralf(float x, int mode);

/* x - n·y exact, n truncated or, when nearest, rounded to even, as __mica_remainder
   (__mica_remainderf.c). */
float __mica_remainderf(float x, float y, int nearest, int *quo);

/* exp(h + l) = (result) · 2^n for |h| at most 150, the result in [0.95, 2.1] (__mica_expf_k.c). */
struct __mica_ff __mica_expf_k(float h, float l, int *n);

/* log(h + l) as a pair, for a finite h > 0 and |l| at most an ulp of h (__mica_logf_k.c). */
struct __mica_ff __mica_logf_k(float h, float l);

/* x = q · π/2 + r for a finite x >= π/4: q mod 4, r as a pair (__mica_rem_pio2f.c). */
int __mica_rem_pio2f(float x, struct __mica_ff *r);

/* sin and cos of r = rh + rl, |r| at most π/4, as pairs (__mica_sinf_k.c, __mica_cosf_k.c). */
struct __mica_ff __mica_sinf_k(float rh, float rl);
struct __mica_ff __mica_cosf_k(float rh, float rl);

/* atan(a/b) in [0, π/2] as a pair, for finite a >= 0 and b > 0 below 2^120 (__mica_atanf_k.c). */
struct __mica_ff __mica_atanf_k(float a, float b);

/* asin(s) - s for s^2 = z <= 1/4 (__mica_asinf_k.c). */
float __mica_asinf_k(float s, float z);

/* e^a/2 + sign · e^-a/2 for 2^-12 <= a <= 89.5, rounded once (__mica_ehalff.c). */
float __mica_ehalff(float a, float sign);

/* log(a + sqrt(a^2 + one)) rounded once, one ±1, a >= 2^-12 (and a >= 1 for -1) (__mica_log_rootf.c). */
float __mica_log_rootf(float a, float one);

/* erf(a) - a = a R(a^2) for |a| < 0.5 (__mica_erff_k.c); erfc(x) = (result) · 2^n for 0.5 <= x <= 10.1
   (__mica_erfcf_k.c). */
float __mica_erff_k(float a);
struct __mica_ff __mica_erfcf_k(float x, int *n);

/* 1/Γ(1 + t) - 1 for |t| <= 1/2 (__mica_rgamf.c); Γ(x) for -8 < x < 8 not an integer <= 0, signed
   (__mica_gammaf_small.c); log Γ(x) for 8 <= x < 2^40 (__mica_lgammaf_big.c); log |Γ(x)| for
   -2^23 < x <= -8 not an integer (__mica_lgammaf_neg.c); all pairs. */
struct __mica_ff __mica_rgamf(float t);
struct __mica_ff __mica_gammaf_small(float x);
struct __mica_ff __mica_lgammaf_big(float x);
struct __mica_ff __mica_lgammaf_neg(float x);

/* The small tier's own members (docs/libc.md § The small math tier, libc/src/math/small/): the double
   transcendental functions of a sysroot built with -mmath=small, in plain binary64 arithmetic with
   short polynomials and no table, but for pow's and the gamma functions' logarithm. */

/* y · 2^n rounded once into binary64, subnormals included; ERANGE on overflow, and on a subnormal or
   zero result that is inexact — always when `inexact`, else when the scaling loses bits
   (__mica_small_scaled.c). */
double __mica_small_scaled(double y, int n, int inexact);

/* sqrt(w) for w positive and normal (__mica_small_sqrt.c). */
double __mica_small_sqrt(double w);

/* e^r - 1 = r + r^2 P(r) for |r| <= 0.3474 (__mica_small_em1.c). */
double __mica_small_em1(double r);

/* e^(hi + lo) = (1 + result) · 2^n for |hi| at most 746 and |lo| at most 2^-40 |hi|; the result in
   [-0.293, 0.415] (__mica_small_expk.c). */
double __mica_small_expk(double hi, double lo, int *n);

/* log(z) = f - (result) for x = z · 2^m, z in [√½, √2), f = z - 1 in *f, x positive and finite
   (__mica_small_logk.c). */
double __mica_small_logk(double x, int *m, double *f);

/* y · log(x) as a pair to some 2^-64 of it, for x positive and finite (__mica_small_ylogx.c). */
struct __mica_dd __mica_small_ylogx(double x, double y);

/* x = q · π/2 + r, |r| at most π/4 or a little more: q mod 4, r as r[0] + r[1], r[0] rounded
   (__mica_small_rem_pio2.c). */
int __mica_small_rem_pio2(double x, double *r);

/* The same for a finite |x| from 2^20 · π/2 on, by Payne and Hanek's method (__mica_small_rem_big.c). */
int __mica_small_rem_big(double x, double *r);

/* sin and cos of r + rl for |r| at most π/4 and rl below an ulp of r (__mica_small_sin_k.c,
   __mica_small_cos_k.c). */
double __mica_small_sin_k(double r, double rl);
double __mica_small_cos_k(double r, double rl);

/* atan(n/d) for n >= 0 and d > 0 below 2^1022 (__mica_small_atan.c); asin(s) - s for s^2 = z at most
   1/4 (__mica_small_asin_k.c). */
double __mica_small_atan(double n, double d);
double __mica_small_asin_k(double s, double z);

/* erfc x = (result) · 2^n for 0.75 <= x < 27.3 (__mica_small_erfc_k.c). */
double __mica_small_erfc_k(double x, int *n);

/* w with 1/Γ(1 + t) = 1 + t w, or with `two` 1 1/Γ(2 + t) = 1 + t w, or with `two` 2 the first w less
   γ's leading part, for |t| <= 1/2 (__mica_small_rgam.c);
   log Γ(x) · sc as a pair for x >= 8 (__mica_small_lgamma_big.c); |sin(π x)| for x not an integer below
   2^52 (__mica_small_sinpi.c). */
double __mica_small_rgam(double t, int two);
struct __mica_dd __mica_small_lgamma_big(double x, double sc);
double __mica_small_sinpi(double x);

#endif
