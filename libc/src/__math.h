/* What math.h's transcendental members share (docs/libc.md § Transcendental functions). A value
   carried beyond a double's precision is a pair hi + lo, |lo| at most an ulp of hi; products are
   made exact by splitting each factor into its top 21 bits and the rest, so no fma is needed. */
#ifndef __B8_MATH_INTERNAL_H
#define __B8_MATH_INTERNAL_H

#include "__fp.h"

/* hi + lo: a value to some 2^-100 of hi. */
struct __b8_dd {
    double hi;
    double lo;
};

/* s + e = a + b exactly, whatever their sizes (Knuth's two-sum). */
#define __B8_TWO_SUM(s, e, a, b) do { \
        double __ts_a = (a), __ts_b = (b), __ts_v; \
        (s) = __ts_a + __ts_b; \
        __ts_v = (s) - __ts_a; \
        (e) = (__ts_a - ((s) - __ts_v)) + (__ts_b - __ts_v); \
    } while (0)

/* s + e = a + b exactly when |a| >= |b| or a is 0 (Dekker's fast two-sum). */
#define __B8_FAST_TWO_SUM(s, e, a, b) do { \
        double __fs_a = (a), __fs_b = (b); \
        (s) = __fs_a + __fs_b; \
        (e) = __fs_b - ((s) - __fs_a); \
    } while (0)

/* h = a with its low 32 bits cleared: the top 21 bits of the significand, so a product of two such
   parts, or of one and the 32 bits left over, is exact. */
#define __B8_HI21(h, a) do { \
        union __b8_dbits __h_v; \
        __h_v.d = (a); \
        __h_v.b[0] = 0; \
        __h_v.b[1] = 0; \
        __h_v.b[2] = 0; \
        __h_v.b[3] = 0; \
        (h) = __h_v.d; \
    } while (0)

/* a · b to some 2^-72 of it, hi the larger part (__b8_mul_dd.c). */
struct __b8_dd __b8_mul_dd(double a, double b);

/* n / d to some 2^-100 of it; d need not be normalized (__b8_div_dd.c). */
struct __b8_dd __b8_div_dd(struct __b8_dd n, struct __b8_dd d);

/* c[0] + x (c[1] + x (... c[k-1])), by Horner's rule (__b8_poly.c). */
double __b8_poly(double x, const double *c, int k);

/* y · 2^n by the exponent field: y a normal double or 0, and the result normal (__b8_scale2.c). */
double __b8_scale2(double y, int n);

/* y · 2^n rounded once into binary64, subnormals included; ERANGE on overflow, and on a result
   below DBL_MIN that is inexact — always when `inexact`, else when the scaling loses bits
   (__b8_scaled.c). */
double __b8_scaled(double y, int n, int inexact);

/* x, with ERANGE when it is subnormal: the result of a function f(x) = x + O(x^2) or O(x^3), which
   is never exact (__b8_tiny.c). */
double __b8_tiny(double x);

/* The float nearest r, a float function's double result: ERANGE when it overflows to an infinity
   from a finite r, or is subnormal or zero from a nonzero r and either `inexact` or not r itself
   (__b8_narrow.c). */
float __b8_narrow(double r, int inexact);

/* exp(hi + lo) = (result) · 2^n for |hi| at most 746, the result in [0.98, 2.03] (__b8_expk.c). */
struct __b8_dd __b8_expk(double hi, double lo, int *n);

/* log(z) where hi + lo = z · 2^m, z in [0.75, 1.5), for a finite hi > 0 (__b8_logk.c). */
struct __b8_dd __b8_logk(double hi, double lo, int *m);

/* log(hi + lo), m · log 2 included (__b8_log_dd.c). */
struct __b8_dd __b8_log_dd(double hi, double lo);

/* x = q · π/2 + r, |r| at most π/4, for a finite |x| > π/4: q mod 4, r as a pair (__b8_rem_pio2.c). */
int __b8_rem_pio2(double x, struct __b8_dd *r);

/* sin and cos of r = rh + rl, |r| at most π/4 (__b8_sin_k.c, __b8_cos_k.c). */
struct __b8_dd __b8_sin_k(double rh, double rl);
struct __b8_dd __b8_cos_k(double rh, double rl);

/* atan(t) for t = th + tl in [0, 1] within 1/32 of j/16, and atan(a) for a > 1 (__b8_atan_k.c). */
struct __b8_dd __b8_atan_k(double th, double tl, int j);
struct __b8_dd __b8_atan_big(double a);

/* asin(s) - s for s^2 = z <= 1/4 (__b8_asin_k.c). */
double __b8_asin_k(double s, double z);

/* sqrt(v) as a pair, v >= 0 (__b8_sqrt_dd.c). */
struct __b8_dd __b8_sqrt_dd(double v);

/* e^a/2 + sign · e^-a/2 for 0.5 <= a < 22, rounded once (__b8_ehalf.c). */
double __b8_ehalf(double a, double sign);

/* log(a + sqrt(a^2 + one)), one ±1, a >= 0 (and a >= 1 for -1) below 2^28 (__b8_log_root.c). */
struct __b8_dd __b8_log_root(double a, double one);

/* erf(a) for 0 <= a < 0.5 as a pair (__b8_erf_small.c); erfc(a) = result · 2^n for 0.5 <= a < 27.3
   (__b8_erfc_core.c). */
struct __b8_dd __b8_erf_small(double a);
struct __b8_dd __b8_erfc_core(double a, int *n);

/* 1/Γ(1 + t) for |t| <= 1/2 (__b8_rgam.c); Γ(x) for -8 < x < 8 not an integer <= 0, signed
   (__b8_gamma_small.c); log Γ(x) for x >= 8 (__b8_lgamma_big.c); log |Γ(x)| for x <= -8 not an integer,
   below 2^52 in magnitude (__b8_lgamma_neg.c); |sin(π x)| for x not an integer below 2^52
   (__b8_sinpi.c). */
struct __b8_dd __b8_rgam(double t);
struct __b8_dd __b8_gamma_small(double x);
struct __b8_dd __b8_lgamma_big(double x);
struct __b8_dd __b8_lgamma_neg(double x);
struct __b8_dd __b8_sinpi(double x);

#endif
