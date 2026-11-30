# Bitty8 runtime

`libb8rt.b8a` holds the C start-up code and the helpers the compiler calls for operations Bitty8
has no instruction for. Its sources are the assembly files under `rt/`, one archive member each:

| Member | Defines |
| --- | --- |
| `crt0.b8o` | `_start` and the `.vectors` section |
| `trap.b8o`, `irq.b8o` | the default `__trap` and `__irq` handlers |
| `mul16.b8o` | `__mul16` |
| `udiv16.b8o` | `__udiv16`, `__umod16` |
| `div16.b8o` | `__div16`, `__mod16` (pulls `udiv16`) |
| `shift16.b8o` | `__shl16`, `__shr16`, `__sar16` |
| `mul32.b8o` | `__mul32` |
| `udiv32.b8o` | `__udiv32`, `__umod32` (pulls `udiv16`) |
| `div32.b8o` | `__div32`, `__mod32` (pulls `udiv32`) |
| `shift32.b8o` | `__shl32`, `__shr32`, `__sar32` |
| `mul64.b8o` | `__mul64` |
| `udiv64.b8o` | `__udiv64`, `__umod64` (pulls `udiv32`) |
| `div64.b8o` | `__div64`, `__mod64` (pulls `udiv64`) |
| `shift64.b8o` | `__shl64`, `__shr64`, `__sar64` |

Build it with the toolchain:

```
b8as rt/crt0.s        (and each other rt/*.s)
b8ar c libb8rt.b8a rt/crt0.b8o rt/trap.b8o rt/irq.b8o rt/mul16.b8o …
```

The `rtcheck/` member of the workspace builds the archive the same way in-process and runs every
helper in the emulator against host arithmetic: every pair of an edge-dense operand set, every pair
of 8-bit operands (sign-extended too), and seeded random pairs (a million per 16-bit helper, 200 000
per 32-bit one, 100 000 per 64-bit one), checking after each call that Y, SP and the I flag came back
unchanged. A 64-bit shift runs every edge value by every count from 0 to 130 and by 255, 256,
0x7FFF, 0x8000 and 0xFFFF.

`b8cc --make-sysroot DIR` writes the same archive, byte for byte, as `DIR/libb8rt.b8a`, with its
`crt0` member beside it as `DIR/crt0.b8o` and `libb8host.b8a` built the same way (`cc.md` § The
sysroot); the compiler carries the sources, so no checkout is needed.

## Start-up

`crt0` is linked first, as an object: nothing refers to `_start`, so a link would never pull it from
the archive (`b8ar x libb8rt.b8a crt0.b8o` extracts it):

```
b8ld -o prog.bin crt0.b8o prog.b8o libc.b8a libb8host.b8a libb8rt.b8a
```

`libb8host.b8a` is the emulator's system stubs (`abi.md` § Stubs), built the same way from
`sys/hosted/*.s`; a program for a board links that board's stubs in its place.

RESET lands on `_start`, which:

1. sets SP to `__stack_top`;
2. zeroes `.bss`, a byte at a time from `__bss_start` up to `__bss_end`;
3. copies `__data_size` bytes from `__data_load` to `__data_start`, unless the two are equal
   (`.data` loaded in place);
4. calls `main` (no `argc`/`argv`);
5. calls `exit` with `main`'s D, since returning from `main` is calling `exit` (C99 §5.1.2.2.3).
   The C library's `exit`, in `libc.b8a`, which a link searches first, flushes the streams
   (`libc.md` § Streams); without a C library the archive's own `exit` member is pulled, which
   makes the pushed status service 0's block (`abi.md` § System calls) and ends the program.

Its `.vectors` section is `__trap`, `_start`, `__irq`. The archive's `__trap` and `__irq` are each
`DI` then `HLT` for ever; each is its own member, pulled only when the program does not define the
name, so a program overrides either by defining it. Hosted, the emulator serves TRAP itself and the
TRAP vector is never used.

## Helper conventions

- **16-bit helpers** use registers: left operand in D, right operand in X, result in D (and a
  second result in X where noted). They clobber A, B, X and F, and preserve Y and SP.
- **32-bit helpers** use the normal C calling convention (`abi.md`): operands pushed right to
  left, result in D (low word) and X (high word), caller removes the arguments. They clobber A, B,
  X and F, preserve Y and SP, and may overwrite their argument slots, as any C function may.
- **64-bit helpers** take their operands as the compiler holds a `long long`, on the stack: the
  left operand pushed first (eight bytes, low word at the lower address), then the right one, so on
  entry the right operand is at `[SP+2..9]` and the left at `[SP+10..17]`; a shift pushes its count
  as one word, so the count is at `[SP+2..3]` and the value at `[SP+4..11]`. **The result replaces
  the left operand**, and the caller removes the right one (8 bytes, or the count's 2), which leaves
  the result on the top of its stack. They clobber A, B, X and F and the right operand's bytes, and
  preserve Y and SP.
- No helper changes the I flag.
- A shift count is read as unsigned. A count of the width or more (16, 32 for `long`, 64 for
  `long long`) gives 0, and for an arithmetic shift a copy of the sign in every bit; C leaves it
  undefined.
- Division by zero gives a quotient of all ones (−1 for the signed helpers) and a remainder equal
  to the dividend, with no trap. The most negative value divided by −1 gives itself, remainder 0.
- Signed division follows C: the quotient rounds toward zero and the remainder takes the
  dividend's sign.

| Helper | Operation |
| --- | --- |
| `__mul16` | D ← D × X (low 16 bits; serves signed and unsigned) |
| `__udiv16` | D ← D ÷ X, X ← D mod X (unsigned) |
| `__umod16` | D ← D mod X (unsigned) |
| `__div16` | D ← D ÷ X, X ← D mod X (signed) |
| `__mod16` | D ← D mod X (signed) |
| `__shl16`, `__shr16`, `__sar16` | D ← D shifted by X (left, logical right, arithmetic right) |
| `__mul32` | `long __mul32(long a, long b)`, the low 32 bits |
| `__udiv32`, `__umod32` | `unsigned long f(unsigned long a, unsigned long b)` |
| `__div32`, `__mod32` | `long f(long a, long b)` |
| `__shl32`, `__shr32`, `__sar32` | `long f(long a, int n)` |
| `__mul64` | a ← a × b, the low 64 bits (serves signed and unsigned) |
| `__udiv64`, `__umod64` | a ← a ÷ b, a ← a mod b (unsigned); `__udiv64` also b ← a mod b |
| `__div64`, `__mod64` | a ← a ÷ b, a ← a mod b (signed); `__div64` also b ← a mod b |
| `__shl64`, `__shr64`, `__sar64` | a ← a shifted by n (left, logical right, arithmetic right) |

For `int`, constant shifts, multiplication by small constants and division by powers of two are
inlined by the compiler and never reach these helpers. For `long`, only a constant shift of 0 or 16
to 31 is inlined (a move of words and a 16-bit shift); every other `*`, `/`, `%` and shift calls the
32-bit helper, its arguments being the two operands the compiler has already pushed. For `long long`,
every `*`, `/`, `%` and shift, by a constant or not, calls the 64-bit helper over the two operands
already pushed; `+`, `-`, the bitwise operators, negation and the comparisons are inline.

## 16-bit multiply

Shift-and-add, most significant multiplier bit first. The product is in X, the multiplicand in Y
(saved and restored); the multiplier's high byte shifts out of A with B counting eight bits, then
its low byte. `ADD X, X` doubles the product and `ADD X, Y` adds the multiplicand, so there is no
memory traffic in the loop: about 6 instructions per bit.

## 16-bit unsigned divide

Restoring division. The remainder lives in D, the quotient in X (doubled with `ADD X, X`,
incremented with `INC X`), the dividend in Y, and the divisor and step counter on the stack. Each
step stashes the remainder to shift the dividend's top bit out through D. The counter starts at 17:
passes 1–16 each produce a quotient bit, and pass 17 exits before using its bit. A remainder that
overflows 16 bits always fits the divisor and is reduced without a trial. About 20 instructions
per bit. A zero divisor needs no test: every trial subtraction fits, giving all ones and the
dividend. `__umod16` calls `__udiv16` and moves X to D.

## 16-bit signed divide

A zero divisor returns at once (−1 and the dividend). Otherwise divide the magnitudes with
`__udiv16`, then fix the signs: the quotient is negated when the operands' signs differ, the
remainder when the dividend is negative. Negating D is `NOT A`, `NOT B`, `ADD B, #1`, `ADC A, #0`.
−32768 has magnitude 0x8000 unsigned, so −32768 ÷ −1 comes out as −32768.

## 16-bit shifts

The count is first checked against 16 (a non-zero high byte or a low byte of 16 or more takes the
0 / sign result at once). A count of 8 or more moves a byte (`LD A, B` and a cleared or
sign-filled byte), then X counts the remaining bits down, one `SHL B`/`ROL A` (or `SHR A`/`ROR B`,
`SAR A`/`ROR B`) per bit. At most 7 single-bit steps.

## 32-bit helpers

| Helper | Algorithm |
| --- | --- |
| `__mul32` | Shift-and-add over a 4-byte product on the stack, most significant bit of b first: double the product, add a when the bit is set. b's words are walked out of X (`MOV D, X` puts the top bit in N, `ADD X, X` moves to the next); a zero high word of b is skipped. About 17 instructions per bit. |
| `__udiv32` | When both operands fit 16 bits and b is not zero, `__udiv16`. Otherwise restoring division over 32 steps: remainder R (on the stack) and dividend N (in a's slot) shift left together as one 64-bit value with `LD`/`ROL`/`ST` chains, N's freed low bit taking each quotient bit. About 32 instructions per step. It leaves the quotient in a's slot and the remainder in b's. |
| `__umod32` | Pushes a copy of its arguments, calls `__udiv32`, returns the copy's b slot. |
| `__div32` | A zero divisor returns at once (−1, remainder a). Otherwise pushes the magnitudes, calls `__udiv32`, and fixes the signs as `__div16` does; it too leaves the quotient in a's slot and the remainder in b's. |
| `__mod32` | Pushes a copy of its arguments, calls `__div32`, returns the copy's b slot. |
| `__shl32`, `__shr32`, `__sar32` | The value shifts in its argument slot: by a word when the count is 16 or more, by a byte when 8 or more, then one bit at a time through `LD`/`ROL`/`ST` chains. |

With a 32-bit `int` (`b8cc -mint32`, `abi.md` § The 32-bit int) the same helpers serve `int` and
`unsigned int`, which are held and passed as `long` is; nothing here changes, and `libb8rt.b8a` is
the same file in either sysroot. A shift of a 32-bit value by a constant from 1 to 15 calls a shift
helper too, as it does for a `long`.

## 64-bit helpers

| Helper | Algorithm |
| --- | --- |
| `__mul64` | Shift-and-add from b's low bit up, over a product P of eight bytes on the stack: b shifts right in its slot (`SHR`/`ROR` chains), a set bit adds a to P (`ADD`/`ADC` chains), and a doubles in its slot. The loop ends as soon as b is zero, so a multiplier of k bits takes k steps, about 60 instructions each. |
| `__udiv64` | When a and b both fit 32 bits and b is not zero, `__udiv32` on copies of their low halves. Otherwise restoring division over 64 steps: the remainder R (on the stack) and the dividend N (in a's slot) shift left together as one 128-bit value, N's freed low bit taking each quotient bit; a trial `SUB`/`SBC` chain sets only the flags, and the subtraction is made in place when it fits. A remainder that overflows 64 bits always fits and is reduced without a trial. About 70 instructions per step. It leaves the quotient in a's slot and the remainder in b's. |
| `__umod64` | Pushes a copy of its operands, calls `__udiv64`, and writes the copy's b slot over a. |
| `__div64` | A zero divisor writes −1 over a and a over b at once. Otherwise the signs go into Y (saved), each negative operand is negated in place by a local eight-byte negation (`CLR`, `SUB`/`SBC`, `ST` per byte, through X), the magnitudes are divided by `__udiv64` on a copy, and the quotient is negated when the signs differ and the remainder when a was negative. `LLONG_MIN`'s magnitude is 2^63 unsigned, so `LLONG_MIN ÷ −1` comes out as `LLONG_MIN`, remainder 0. |
| `__mod64` | Pushes a copy of its operands, calls `__div64`, and writes the copy's b slot over a. |
| `__shl64`, `__shr64`, `__sar64` | A count with a nonzero high byte or of 64 or more fills a with 0 (or its sign). Otherwise the value moves a byte at a time while 8 or more bits remain (the top byte of an arithmetic shift taking the sign), then shifts one bit at a time through `LD`/`ROL`/`ST` (or `SHR`, `SAR` / `ROR`) chains over its four words, X counting. At most 7 byte moves and 7 bit steps. |

`libb8rt.b8a` is the same file in either sysroot with these members too: they work on bytes and
words whatever `int` is.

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
- The 32-bit helpers live in memory: 16-bit `LD`/`ST` of D through `[SP+o]` leave C alone, so a
  four-byte shift or add is a chain of `LD D` / `ROL B` / `ROL A` / `ST` with the carry crossing
  each load and store.
- Without `SBC r, #n`, a 16-bit ordered compare against a constant goes through
  `ADD B, #lo(-k)` / `ADC A, #hi(-k)` with inverted C (`abi.md`). No helper needs it, but
  compiled code will; measure how often once the compiler runs.
