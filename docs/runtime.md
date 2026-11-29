# Bitty8 runtime helpers

The compiler calls these for operations Bitty8 has no instruction for. They live in
`libb8rt.b8a`, one helper per member. The code below is a **draft**: it has been checked by hand
against `bitty8.md`, not run. Each routine becomes a test case once the assembler and emulator
exist, checked against host C over edge values (0, 1, −1, 0x7FFF, 0x8000, 0xFFFF) and random
pairs.

## Conventions

- **16-bit helpers** use registers: left operand in D, right operand in X, result in D (and a
  second result in X where noted). They clobber A, B, X and F, and preserve Y and SP.
- **32-bit helpers** use the normal C calling convention (`abi.md`): operands pushed right to
  left, result in D (low word) and X (high word), caller removes the arguments.
- Shift counts of 16 or more (32 or more for `long`) are undefined behaviour in C; the helpers
  then return garbage after a long loop.
- Division by zero returns quotient 0xFFFF (all ones) and remainder = dividend, with no trap.

| Helper | Operation |
| --- | --- |
| `__mul16` | D ← D × X (low 16 bits; serves signed and unsigned) |
| `__udiv16` | D ← D ÷ X, X ← D mod X (unsigned) |
| `__umod16` | D ← D mod X (unsigned) |
| `__div16` | D ← D ÷ X, X ← D mod X (signed, rounding toward zero) |
| `__mod16` | D ← D mod X (signed; takes the dividend's sign) |
| `__shl16`, `__shr16`, `__sar16` | D ← D shifted by X |
| `__mul32`, `__udiv32`, `__umod32`, `__div32`, `__mod32` | `long` versions (C convention) |
| `__shl32`, `__shr32`, `__sar32` | `long a` shifted by `int n` (C convention) |

Constant shifts, multiplication by small constants and division by powers of two are inlined
by the compiler and never reach these helpers.

## 16-bit multiply

Shift-and-add, most significant bit first. The multiplier's high byte is processed from A with
B as the bit counter, then its low byte, so no bit counter needs memory.

```
; __mul16: D = D * X (low 16 bits). Clobbers A, B, X. Preserves Y.
__mul16:  PUSH Y
          MOV  Y, D          ; Y = multiplicand
          MOV  D, X          ; A = multiplier high byte, B = low byte
          PUSH D             ; [SP+0] = multiplier low byte
          LD   X, #0         ; X = product
          LD   B, #8
.hi:      ADD  X, X          ; product *= 2
          SHL  A             ; next multiplier bit -> C
          JNC  .hi_skip
          ADD  X, Y          ; product += multiplicand
.hi_skip: DEC  B
          JNZ  .hi
          LD   A, [SP+0]     ; low byte
          LD   B, #8
.lo:      ADD  X, X
          SHL  A
          JNC  .lo_skip
          ADD  X, Y
.lo_skip: DEC  B
          JNZ  .lo
          MOV  D, X
          ADD  SP, #2
          POP  Y
          RET
```

About 6 instructions per bit and 35 bytes.

## 16-bit unsigned divide

Restoring division. The remainder lives in D, the quotient in X (doubled with `ADD X, X`,
incremented with `INC X`), the dividend in Y, and the divisor and bit counter on the stack.
Each step briefly stashes the remainder to shift the dividend's top bit out through D.

```
; __udiv16: D = D / X, X = D % X (unsigned). Clobbers A, B. Preserves Y.
__udiv16: PUSH Y
          PUSH X             ; divisor M
          MOV  Y, D          ; Y = dividend N
          LD   D, #17
          PUSH D             ; [SP+0] = counter; M at [SP+2..3]
          LD   X, #0         ; X = quotient Q
          LD   D, #0         ; D = remainder R
.loop:    PUSH D             ; stash R (counter now at [SP+2])
          MOV  D, Y
          SHL  B
          ROL  A             ; C = next dividend bit
          MOV  Y, D
          LD   A, [SP+2]
          DEC  A             ; Z = done; C unchanged
          ST   [SP+2], A
          POP  D             ; R back; flags unchanged
          JZ   .done
          ROL  B
          ROL  A             ; R = 2R + bit; C = bit 16 of R
          ADD  X, X          ; Q <<= 1 (no flags)
          JC   .big
          SUB  B, [SP+2]     ; trial R - M
          SBC  A, [SP+3]
          JNC  .fits
          ADD  B, [SP+2]     ; R < M: restore
          ADC  A, [SP+3]
          JR   .loop
.big:     SUB  B, [SP+2]     ; R >= 2^16 > M: always fits;
          SBC  A, [SP+3]     ; the borrow cancels bit 16
.fits:    INC  X             ; Q |= 1
          JR   .loop
.done:    ADD  SP, #4        ; drop counter and M
          POP  Y
          PUSH D             ; swap: D = Q, X = R
          MOV  D, X
          POP  X
          RET

; __umod16: D = D % X (unsigned)
__umod16: CALL __udiv16
          MOV  D, X
          RET
```

The counter starts at 17: passes 1–16 each produce a quotient bit, and pass 17 exits before
using its bit. About 20 instructions per bit.

## 16-bit signed divide

Divide the magnitudes, then fix the signs: the quotient is negative when the operands' signs
differ, and the remainder takes the dividend's sign. Negating D is `NOT A`, `NOT B`,
`ADD B, #1`, `ADC A, #0`.

```
; __div16: D = D / X, X = D % X (signed, toward zero). Clobbers A, B. Preserves Y.
__div16:  PUSH D             ; a
          PUSH X             ; b: [SP+0..1] = b, [SP+2..3] = a
          LD   D, [SP+0]     ; D = b; N = sign of b
          JNN  .b_pos
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
.b_pos:   MOV  X, D          ; X = |b|
          LD   D, [SP+2]     ; D = a; N = sign of a
          JNN  .a_pos
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
.a_pos:   CALL __udiv16      ; D = |a| / |b|, X = |a| % |b|
          PUSH D             ; stash quotient: b at [SP+2..3], a at [SP+4..5]
          LD   A, [SP+5]     ; sign of a
          JNN  .r_pos
          MOV  D, X          ; negate remainder
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
          MOV  X, D
.r_pos:   LD   A, [SP+5]
          XOR  A, [SP+3]     ; N = sign(a) XOR sign(b)
          POP  D             ; quotient; flags unchanged
          JNN  .q_pos
          NOT  A
          NOT  B
          ADD  B, #1
          ADC  A, #0
.q_pos:   ADD  SP, #4
          RET

; __mod16: D = D % X (signed)
__mod16:  CALL __div16
          MOV  D, X
          RET
```

−32768 ÷ −1 overflows (undefined in C) and returns −32768.

## 16-bit shifts

X counts down; `INC X` / `DEC X` set Z, so a zero count does nothing.

```
; __shl16: D = D << X
__shl16:  INC  X
.loop:    DEC  X
          JZ   .done
          SHL  B
          ROL  A
          JR   .loop
.done:    RET

; __shr16: D = D >> X (logical) — same loop with:   SHR A / ROR B
; __sar16: D = D >> X (arithmetic) — same loop with: SAR A / ROR B
```

## 32-bit helpers

C calling convention; the operands are on the stack, which also gives the routines working
space. Algorithms (code to follow with the emulator, where it can be tested):

| Helper | Algorithm |
| --- | --- |
| `__mul32` | Schoolbook over 16-bit halves: `lo(a)·lo(b)` as a full 32-bit product, plus `(hi(a)·lo(b) + lo(a)·hi(b)) << 16`. Needs a 16×16→32 widening multiply: `__mul16` extended to keep the high word, shifting a 32-bit product pair through D and X. |
| `__udiv32` | Restoring division over 32 bits, as `__udiv16` but with remainder and dividend as 4-byte stack slots, shifted with `LD`/`ROL`/`ST` chains. Quotient built in place of the dividend. |
| `__div32`, `__mod32` | Sign fix-up around `__udiv32`, as `__div16`. |
| `__shl32`, `__shr32`, `__sar32` | Shift by 8 with byte moves while n ≥ 8, then single-bit `ROL`/`ROR` chains across the four bytes. |

## Soft float

Single-precision `float` arrives after `long`. The compiler calls libgcc-named helpers
(`__addsf3`, `__subsf3`, `__mulsf3`, `__divsf3`, `__cmpsf2`, `__fixsfsi`, `__floatsisf`, …) with
the C calling convention. Unlike the integer helpers, these are written in C and compiled by our
own compiler, and checked bit-exact against host `float` plus TestFloat-style test vectors.

## What the helpers say about the ISA

- `ADD X, X` / `ADD X, Y` keep `__mul16` to about 6 instructions per bit, with no memory traffic.
- Division is still memory-bound: the remainder, quotient and dividend need three 16-bit
  registers plus a shift path, and only D can shift. A 16-bit shift of X or Y would remove the
  stash in every step.
- Without `SBC r, #n`, a 16-bit ordered compare against a constant goes through
  `ADD B, #lo(-k)` / `ADC A, #hi(-k)` with inverted C (`abi.md`). No helper needs it, but
  compiled code will; measure how often once the compiler runs.
