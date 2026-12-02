/* __mica_small_rgam: w with 1/Γ(1 + t) = 1 + t w, or with `two` 1 1/Γ(2 + t) = 1 + t w, or with `two` 2
   the first w less γ's leading part (γ_lo + t P(t), which tgamma carries with γ_hi as a pair), for
   |t| <= 1/2 — 1/Γ is entire, so a polynomial serves: for 1 + t, w = γ + t P(t), γ (Euler's constant) a pair and P a
   minimax polynomial of degree 15 (relative error 2^-54.4 of 1/Γ(1 + t) - 1); for 2 + t, w = V(t) of
   degree 16 (2^-56.2 of 1/Γ(2 + t) - 1), fitted apart so lgamma near 2 needs no difference of the two;
   all fitted for this library (docs/libc.md § The small math tier). */
#include "__math.h"

#define G_HI 0x1.2788cfc6fb619p-1
#define G_LO -0x1.6cb90701fbfabp-58

static const double P[16] = {
    -0x1.4fcf4026afa2ep-1, -0x1.5815e8fa27048p-5, 0x1.5512320b43fc3p-3, -0x1.59af103c34091p-5,
    -0x1.3b4af28484cdbp-7, 0x1.d919c527f5e3ep-8, -0x1.317112cd907adp-10, -0x1.c364fe6ea4ad3p-13,
    0x1.0c8a788c40b3bp-13, -0x1.51ce8b1fc1d2bp-16, -0x1.4fac5ba0640a4p-20, 0x1.30251ccd309d8p-20,
    -0x1.b9b5835ed55abp-23, 0x1.a3ffaa3687f14p-28, 0x1.5f9db40ccf632p-28, -0x1.4231f6cd26edap-30
};

static const double V[17] = {
    -0x1.b0ee6072093cep-2, -0x1.dd603fb6ac11bp-3, 0x1.875ac57822509p-3, -0x1.92449b66f2a55p-6,
    -0x1.2119851175773p-6, 0x1.06e8179e66ec2p-7, -0x1.a5b350a699593p-11, -0x1.7a5da9eb3f578p-12,
    0x1.3156555ef2439p-13, -0x1.265ee4f8ea6afp-16, -0x1.5b7d1ef379781p-19, 0x1.674d349f47c23p-20,
    -0x1.b945fabba5d52p-23, -0x1.6a6d473f4fe11p-33, 0x1.b0e5a5ea3490fp-28, -0x1.5aa17ce4b90b2p-30,
    0x1.244857e1e8d1cp-34
};

double __mica_small_rgam(double t, int two)
{
    double d;

    if (two == 1)
        return __mica_poly(t, V, 17);
    d = G_LO + t * __mica_poly(t, P, 16);
    return two ? d : G_HI + d;
}
