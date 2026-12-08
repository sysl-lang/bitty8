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
| `sfcore.b8o` | the narrow soft-float core every `float` helper calls: `__sf_unpack`, `__sf_pack`, `__sf_norm`, `__sf_shrj` |
| `sfadd.b8o` | `__addsf3`, `__subsf3` (pulls `sfcore`) |
| `sfmul.b8o` | `__mulsf3` (pulls `sfcore`) |
| `sfdiv.b8o` | `__divsf3` (pulls `sfcore`) |
| `sfcmp.b8o` | `__cmpsf2` |
| `sffloat.b8o` | `__floatsisf`, `__floatunsisf`, `__floatdisf`, `__floatundisf` (pulls `sfcore`) |
| `sffix.b8o` | `__fixsfsi`, `__fixunssfsi`, `__fixsfdi`, `__fixunssfdi` (pulls `sfcore`) |
| `dfcore.b8o` | the wide soft-float core every `double` helper calls: `__fp_unpack_d`, `__fp_pack_d`, `__fp_norm`, `__fp_shr`, `__fp_shrj`, `__fp_shl1`, `__fp_shr1`, `__fp_mzero`, `__fp_from_int`, `__fp_fix` |
| `dfadd.b8o` | `__adddf3`, `__subdf3`, `__fp_add` (pulls `dfcore`) |
| `dfmul.b8o` | `__muldf3` (pulls `dfcore`) |
| `dfdiv.b8o` | `__divdf3` (pulls `dfcore`) |
| `dfcmp.b8o` | `__cmpdf2` |
| `dfconv.b8o` | `__floatsidf`, `__floatunsidf`, `__floatdidf`, `__floatundidf`, `__fixdfsi`, `__fixunsdfsi`, `__fixdfdi`, `__fixunsdfdi` (pulls `dfcore`) |
| `sfdf.b8o` | `__extendsfdf2`, `__truncdfsf2` (pulls `sfcore` and `dfcore`) |

Build it with the toolchain:

```
b8as rt/crt0.s        (and each other rt/*.s)
b8ar c libb8rt.b8a rt/crt0.b8o rt/trap.b8o rt/irq.b8o rt/mul16.b8o …
```

The `rtcheck/` member of the workspace builds the archive the same way in-process and runs every
helper in the emulator over every pair of an edge-dense operand set, every pair of 8-bit operands
(sign-extended too) and a sample of 512 seeded random pairs per helper, checking after each call that
Y, SP and the I flag came back unchanged, and holds every result to one captured once (§ Testing). A
64-bit shift runs every edge value by every count from 0 to 130 and by 255, 256, 0x7FFF, 0x8000 and
0xFFFF. The floating helpers' results were captured bit for bit from the host's IEEE `f32` and `f64`
arithmetic (§ Soft float).

### Testing

No test computes what a helper should answer. The expected results were computed once by a throwaway
program — host integer arithmetic for the 16-, 32- and 64-bit helpers, the host's `f32` and `f64` for
the floating ones, a NaN made canonical — and written into `rtcheck`'s `tests_helpers_vectors.sysl`
and `tests_float_vectors.sysl`. For each helper there are two arrays:

- **`<name>_sample`**, 512 cases from a seeded generator (the first 512 of the random sweep the tests
  used to run live), each as its operands and its result: the test runs them and holds each result
  bit for bit, naming the first few that differ.
- **`<name>_digests`**, for the deterministic cases the test makes itself — every pair of the edge set,
  every pair of bytes, every count — which are too many to write out (190 000 for a 16-bit divide):
  a digest of each run of 4096 results in order (`sweep.sysl`'s `digest`, FNV-1a over 64-bit words,
  so any single result changed changes it). A run whose digest differs is named by its range and its
  first and last operands.

`tests_defined.sysl` and the named-edge tests write their values out by hand. A new or changed
expectation is captured the same way: a throwaway test beside the vectors computes the results with
host arithmetic, checks them against the helper once, writes the arrays to a scratch file, and the
file is copied in; the throwaway is not committed.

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

Its `.vectors` section is `__trap`, `_start`, `__irq`, placed at 0xFFFA. The archive's `__trap` and
`__irq` are each `DI` then `HLT` for ever; each is its own member, pulled only when the program does
not define the name, so a program overrides either by defining it. Hosted, the emulator serves TRAP
itself and the TRAP vector is never used. The NMI vector at 0xFFF8 (`bitty8.md` §3) is not part of
the section and crt0 sets nothing there: nothing in the toolchain or the emulator's runs raises NMI.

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
- **Floating helpers** take their operands where the compiler holds them (`abi.md` § Runtime
  helpers): a `float` binary operation or comparison has a pushed first, then b, so on entry b is at
  `[SP+2..5]` and a at `[SP+6..9]`, and answers in X:D (D for a comparison), the caller dropping
  both; a `double` one has a and b as a 64-bit helper has them and writes the result over a (a
  comparison answers in D, the caller dropping both). A conversion to a `float` or a 32-bit integer
  takes its operand pushed (4 or 8 bytes) and answers in X:D; a conversion to a `double` or a 64-bit
  integer converts an 8-byte slot in place, its operand in the slot's low bytes. They clobber A, B,
  X and F and their operands' bytes, and preserve Y and SP.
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
| `__addsf3`, `__subsf3`, `__mulsf3`, `__divsf3` | X:D ← a + b, a − b, a × b, a ÷ b (`float`) |
| `__adddf3`, `__subdf3`, `__muldf3`, `__divdf3` | a ← a + b, a − b, a × b, a ÷ b (`double`) |
| `__cmpsf2`, `__cmpdf2` | D ← −1, 0, 1 for a <, ==, > b; 2 when unordered |
| `__extendsfdf2`, `__truncdfsf2` | `float` → `double` (exact, in place); `double` → `float` (rounded, X:D) |
| `__floatsisf`, `__floatunsisf`, `__floatdisf`, `__floatundisf` | a signed or unsigned 32- or 64-bit integer → `float` (X:D) |
| `__floatsidf`, `__floatunsidf`, `__floatdidf`, `__floatundidf` | a signed or unsigned 32- or 64-bit integer → `double` (in place) |
| `__fixsfsi`, `__fixunssfsi`, `__fixdfsi`, `__fixunsdfsi` | `float` or `double` → a signed or unsigned 32-bit integer (X:D) |
| `__fixsfdi`, `__fixunssfdi`, `__fixdfdi`, `__fixunsdfdi` | `float` or `double` → a signed or unsigned 64-bit integer (in place) |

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
| `__div64` | A zero divisor writes −1 over a and a over b at once. Otherwise the signs go into Y (saved), each negative operand is negated in place by a local eight-byte negation (`LD A, #0`, `SUB`/`SBC`, `ST` per byte, through X), the magnitudes are divided by `__udiv64` on a copy, and the quotient is negated when the signs differ and the remainder when a was negative. `LLONG_MIN`'s magnitude is 2^63 unsigned, so `LLONG_MIN ÷ −1` comes out as `LLONG_MIN`, remainder 0. |
| `__mod64` | Pushes a copy of its operands, calls `__div64`, and writes the copy's b slot over a. |
| `__shl64`, `__shr64`, `__sar64` | A count with a nonzero high byte or of 64 or more fills a with 0 (or its sign). Otherwise the value moves a byte at a time while 8 or more bits remain (the top byte of an arithmetic shift taking the sign), then shifts one bit at a time through `LD`/`ROL`/`ST` (or `SHR`, `SAR` / `ROR`) chains over its four words, X counting. At most 7 byte moves and 7 bit steps. |

`libb8rt.b8a` is the same file in either sysroot with these members too: they work on bytes and
words whatever `int` is.

## Soft float

`float` (IEEE binary32) and `double` (binary64, which `long double` is too) are computed by the
helpers of the `sf*` members (`float`, over the narrow core in `sfcore`) and the `df*` members
(`double`, over the wide core in `dfcore`), with `sfdf` converting between them, all written from
scratch in Bitty8 assembly. They give IEEE 754's results in round to nearest, ties to even, with
subnormals in and out, signed zeros and infinities. There is no other rounding mode and no exception
flag (`abi.md` § Data types). Every NaN they make is the **canonical quiet NaN** — `0x7FC00000`,
`0x7FF8000000000000`, sign clear — whatever NaN they were given; a NaN operand's payload is not
propagated.

**Two working forms, one per format.** Each helper makes a frame and points Y at it; an operand is
unpacked into a slot of it: the sign (`0x00` or `0x80`), a class (zero, finite, infinite, NaN), a
signed 16-bit exponent E and a significand M — 32 bits for a `float` (a 12-byte slot, the value
M × 2^(E−31)), 64 bits for a `double` (a 16-byte slot, M × 2^(E−63)). A finite value is normalized,
M's top bit set, a subnormal included (its exponent goes below the format's). The 24 or 53
significant bits sit at the top of M, so the bits under them are room for the guard, round and
sticky bits — a whole byte under a `float`'s, whose round bit is M's bit 7; whenever an operation
shifts a 1 out of M, it ORs a 1 into M's bit 0 (**jamming**), which is all the rounding needs of
what was lost. The two slots put S, C and E at the same places and the narrow M is the wide one's
top half, so `sfdf` converts by moving four bytes (and jamming the low four, narrowing).

**A program of floats links no binary64 code.** No `sf*` member refers to a `df*` one or to
`sfdf`, so `__mulsf3` pulls `sfmul` and `sfcore` and nothing of `__muldf3`; a program of doubles
pulls the `df*` members alone. A program calling the four operations, comparisons, every conversion
between `float` and the integers and a few of `math.h`'s float functions links 1909 bytes of soft
float (it was 3157 when each member held a helper's float and double forms side by side); one doing
the same in `double` links 2534 (3157). Both were 1887 and 2501 on the first revision of the
instruction set, whose `CLR A`/`CLR B` were a byte shorter than the `LD r, #0` written now. libccheck's `trnf_float_programs_link_no_double_runtime`
holds both, and rtcheck's `rt_float_members_within_their_byte_budget` holds the float members under
2048 bytes.

| Routine | Algorithm |
| --- | --- |
| `__sf_unpack`, `__fp_unpack_d` | The pattern's significand moved to the top of M (a `float`'s three bytes into M's top three, a `double`'s shifted left 11), the exponent field read: all ones an infinity or a NaN, zero a zero or a subnormal (normalized, with E counting down from −126 or −1022), else E = field − bias and the implicit bit set. |
| `__sf_norm`, `__fp_norm` | M shifted left a byte while its top byte is zero, then a bit at a time until its top bit is set, E counting down. |
| `__sf_shrj`, `__fp_shr`, `__fp_shrj` | M shifted right by a 16-bit count, a byte then a bit at a time (the width or more leaves nothing), the lost bits collected; the `j` forms jam them. |
| `__sf_pack`, `__fp_pack_d` | The biased exponent e = E + bias; e at the format's all-ones or past it is an infinity. e ≤ 0 shifts M right by 1 − e, jammed, to the subnormal position first, so the value is rounded once. The kept bits (M >> 8, or M >> 11) are rounded up when the round bit is set and either the bits under it or the kept bits' lowest are; then the field e − 1 (0 for a subnormal) is added in at the exponent's place, so a rounding carry out of the significand steps the exponent, and one out of the largest finite value makes the infinity's pattern. |
| `__addsf3`, `__fp_add` (`dfadd`) | NaNs, infinities (inf − inf is NaN) and zeros (−0 + −0 is −0, every other sum of zeros +0) answered first. Otherwise the larger magnitude (exponent, then significand) is made a: b's M is shifted right by the exponents' difference, jammed. The same signs add, a carry out shifted back in at the top with its lost bit jammed; different signs subtract b from a, an exact zero being +0 (x − x), else normalized. A shift of 2 or more cancels at most one bit, and one of 0 or 1 loses nothing (nor does a `float`'s shift up to 8, its M's low byte being zeros), so the jammed bit never reaches the round bit. `__subsf3` and `__subdf3` flip b's sign first. |
| `__mulsf3` | The signs XORed, inf × 0 a NaN. The exponents added, plus one. The 24-bit significands multiplied by shift-and-add into a 32-bit accumulator: for each of b's 24 bits, low first (b's three bytes in turn), a's significand is added to the accumulator's top three bytes when the bit is set, and the accumulator shifted right through the carry; the bits it shifts out are the product's low 16, kept only as nonzero and jammed. The accumulator is the significand, then one normalizing step. |
| `__muldf3` | As `__mulsf3`, over a 128-bit product: it starts as b's M in its low half; each step adds a's M to the high half when the product's bit 0 is set and shifts the 128 bits right through the carry. b's low zero byte is skipped first, so 56 steps. The high half is the result, the low half jammed into it. |
| `__divsf3` | x ÷ 0 an infinity, 0 ÷ 0 and inf ÷ inf a NaN, x ÷ inf a zero. Restoring division of the 24-bit significands: when a's is under b's it counts double (E one less), so the quotient's first bit is 1 and the remainder R, three bytes, starts as their difference (2a − b taken modulo 2^24). Each of 24 steps doubles R — a bit carried out of it means it is past b — subtracts b when it fits and records the quotient bit, eight to a byte (a marker bit shifted out of the byte ends it). M is the leading 1 and the 24 bits, shifted so the last is the round bit; a remainder left is jammed. |
| `__divdf3` | The same cases. A remainder R of nine bytes starts as a's M (doubled, with E one less, when it is under b's), and each of 64 steps doubles the quotient, subtracts b's M from R when it fits (setting the quotient's bit) and doubles R. |
| `__cmpsf2`, `__cmpdf2` | No unpacking: either operand a NaN answers 2; two zeros of any sign are equal; different signs order by sign; the same signs order by the magnitudes as unsigned integers (a `SUB`/`SBC` chain over the stack bytes, the sign bits cleared in place), turned round for two negatives. |
| `__extendsfdf2`, `__truncdfsf2` | Unpacked from one format and packed to the other: exact one way, rounded once the other. The narrow M becomes the wide one's top half, or the wide one's top half becomes the narrow M with its low half jammed. |
| `__float*sf` | A 32-bit integer's magnitude is the narrow M, E = 31, normalized. A 64-bit one's is normalized a byte at a time over eight bytes; its top four are M, normalized by at most 7 bits (which shift zeros in only under the round bit), with the low four jammed. Then packed. |
| `__float*df` | The integer sign- or zero-extended to 64 bits in M, negated to its magnitude when negative, given E = 63 and normalized, then packed. |
| `__fix*` | Truncation toward zero: a value under 1 in magnitude (E < 0) is 0, otherwise the significand is shifted right to the integer's place (a `float`'s M put in the high half of a 64-bit result and shifted right by 63 − E; a `double`'s M by 63 − E). A value out of the type's range **saturates**: past the largest the largest, under the smallest the smallest (0 for an unsigned type), and a NaN gives 0. C leaves the conversion undefined there; the compiler's constant folding gives the same answers (`cc.md` § Floating types). |

What one call costs at an ordinary operand (1.1 and 2.7, 123 456 and 1 234 567 890 123, 12 345.68),
in instructions, from the helper's first instruction to its `RET`; the `float` helpers before the
narrow core worked on the 64-bit significand:

| Helper | Instructions | Before | | Helper | Instructions |
| --- | --- | --- | --- | --- | --- |
| `__addsf3` | 209 | 370 | | `__adddf3` | 662 |
| `__subsf3` | 230 | 407 | | `__subdf3` | 711 |
| `__mulsf3` | 644 | 1922 | | `__muldf3` | 4274 |
| `__divsf3` | 695 | 6741 | | `__divdf3` | 7050 |
| `__cmpsf2` | 58 | 58 | | `__cmpdf2` | 86 |
| `__floatsisf` | 174 | 445 | | `__floatsidf` | 567 |
| `__floatdisf` | 214 | 382 | | `__floatdidf` | 492 |
| `__fixsfsi` | 144 | 296 | | `__fixdfsi` | 386 |
| `__fixsfdi` | 150 | 302 | | `__fixdfdi` | 392 |
| `__extendsfdf2` | 211 | 209 | | `__truncdfsf2` | 193 |

The unsigned forms cost a few instructions fewer. The `double` helpers cost what they did; the two
conversions between the formats, now over both cores, cost two more than before (209 and 191). rtcheck's
`rt_float_helpers_within_their_instruction_budgets` holds each `float` helper under a budget about a
tenth above its cost, and `rt_double_helpers_cost_what_they_did` holds the `double` helpers to these
exact counts, their code being what it was.

The members' bytes (`.text`):

| Member | Bytes | | Member | Bytes |
| --- | --- | --- | --- | --- |
| `sfcore` | 406 | | `dfcore` | 952 |
| `sfadd` | 278 | | `dfadd` | 388 |
| `sfmul` | 205 | | `dfmul` | 364 |
| `sfdiv` | 253 | | `dfdiv` | 390 |
| `sfcmp` | 168 | | `dfcmp` | 236 |
| `sffloat` | 272 | | `dfconv` | 204 |
| `sffix` | 327 | | `sfdf` | 103 |
| **float, together** | **1909** | | **double, together** | **2534** |

`rtcheck` holds every helper bit for bit to results captured once from the host's `f32` and `f64`
arithmetic (sysl's, which is IEEE's: it was probed first for ties to even into the subnormals, signed
zeros, overflow and a single rounding from `f64` to `f32`), a result the host made a NaN being the
canonical NaN (§ Testing): every pair of an edge set — ±0, the smallest and largest subnormals, the
smallest normal, ±1, the largest finite value, ±∞, quiet and signalling NaNs, the powers of two where
rounding and the integer conversions turn, values whose sums and products land half way, each with
its neighbours one unit in the last place either side — and 512 seeded random pairs per helper, half
of them with nearby exponents so that sums cancel and round. A conversion runs every power of two,
all-ones run and halfway pattern of its integer width, negated too, and 512 random integers of random
lengths; a conversion from a `float` in an 8-byte slot is given junk in the slot's high half, which
it must not read.

## What the helpers say about the ISA

- `ADD X, X` / `ADD X, Y` keep `__mul16` to about 6 instructions per bit, with no memory traffic.
- Division is still memory-bound: the remainder, quotient and dividend need three 16-bit
  registers plus a shift path, and only D can shift. A 16-bit shift of X or Y would remove the
  stash in every step.
- The 32-bit helpers live in memory: 16-bit `LD`/`ST` of D through `[SP+o]` leave C alone, so a
  four-byte shift or add is a chain of `LD D` / `ROL B` / `ROL A` / `ST` with the carry crossing
  each load and store.
- b8cc does not write `SBC r, #n`, which the machine has (`bitty8.md` §5): a 16-bit ordered compare
  against a constant goes through `ADD B, #lo(-k)` / `ADC A, #hi(-k)` with inverted C (`abi.md`).
  No helper needs it.
- The soft-float core keeps its operands in a frame addressed through `[Y+o]` with `.equ` offsets,
  so every multi-byte step is an unrolled `LD`/op/`ST` chain; `INC`/`DEC` and loads leaving C alone
  is what lets a carry cross them. Two things cost it code: a load sets Z, so no equality test of a
  wide value can ride sticky Z across loads (`__cmpsf2` XORs and ORs the bytes instead), and the
  nine-byte remainder of `__divdf3` subtracts its top byte's borrow as `SBC A, B` with B cleared,
  having no `SBC A, #0`. A conditional branch reaches ±127 bytes, so the special cases of a long
  routine end in nearby `RET`s or `JMP`s.
