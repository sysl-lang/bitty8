# Bitty8

The instruction set architecture. The toolchain's conventions are in `abi.md` (the C ABI),
`object-format.md` (objects, archives, linking), `runtime.md` (compiler helpers) and `libc.md`.

## 1. Design goals

An 8-bit ISA simpler and more regular than the 6502, able to host operating systems, compilers, interpreters, games and embedded code.

- Regular encoding: the high nibble of an opcode names the operation, the low nibble names register and addressing mode.
- Minimal hardware: one ALU, one addressing-mode decoder shared by all memory instructions.
- Orthogonality: every 8-bit ALU op accepts every source mode; X and Y are interchangeable as bases with an offset.
- Efficient multi-byte arithmetic: byte-wise carry chains (ADC, SBC, ROL, ROR), binary or decimal (DAA), and the common 16-bit operations on D in one instruction.
- Buildable in mid-70s NMOS: every instruction is a sequence over one 8-bit ALU, one shifter and the 16-bit address adder (§10, Hardware).
- A good C target: arguments and locals live at `[SP+o]`, so the stack is as cheap to reach as a register file.
- 64 KB address space, little-endian, memory-mapped I/O.
- Common operations in one byte; instructions 1 to 3 bytes long, all on one opcode page.

## 2. Registers and flags

Two 8-bit data registers, which together form a 16-bit accumulator, plus two 16-bit pointers, a stack pointer and the program counter.

| Register | Width | Purpose |
| --- | --- | --- |
| A | 8 | Data; high byte of D |
| B | 8 | Data; low byte of D |
| D | 16 | A:B pair — 16-bit loads and stores, bridge to X/Y |
| X | 16 | Pointer / general 16-bit |
| Y | 16 | Pointer / general 16-bit |
| SP | 16 | Stack pointer |
| PC | 16 | Program counter |
| F | 8 | Flags |

D is not a separate register: writing D writes A and B, and writing A or B changes D.

**F layout** (bits 6–7 read as 0, writes ignored):

| Bit | Flag | Meaning |
| --- | --- | --- |
| 0 | C | Carry out of addition; **borrow** out of subtraction (set when the unsigned result went below zero) |
| 1 | Z | Result zero. **Sticky on ADC and SBC:** Z stays set only if it was already set and this byte is zero, so a multi-byte chain leaves Z for the whole value |
| 2 | V | Signed overflow |
| 3 | N | Result's top bit (bit 7, or bit 15 for 16-bit) |
| 4 | I | Interrupts enabled |
| 5 | H | Half carry: carry out of bit 3 of an 8-bit `ADD` or `ADC`, read by `DAA` alone |

Because I lives in F, `PUSH F`, `POP F`, interrupt entry and `RETI` save and restore the interrupt state with the flags.

## 3. Memory model, stack, vectors and reset

A flat 64 KB little-endian space; the stack grows down in ordinary memory, and four vectors sit at the top.

- 16-bit words are stored low byte first. `LD D, [nn]` loads B from `nn` and A from `nn+1`.
- Memory-mapped I/O; no banking, no zero page.
- **Push** = decrement SP, then write. SP always points at the last byte pushed.
- A 16-bit push writes the high byte first, so the word sits little-endian in memory: after `PUSH X`, `[SP+0]` is XL and `[SP+1]` is XH, and `LD X, [SP+0]` reads it back.
- `CALL` pushes the address of the next instruction; `RET` pops it.

| Vector | Address (little-endian word) |
| --- | --- |
| NMI | `0xFFF8` |
| TRAP | `0xFFFA` |
| RESET | `0xFFFC` |
| IRQ | `0xFFFE` |

**Reset state:** PC ← word at `0xFFFC`; I = 0; every other register and flag is undefined. The first instructions must set SP (`LD SP, #nn`).

## 4. Addressing modes

One 3-bit mode field serves every 8-bit instruction; 16-bit instructions use a 2-bit subset.

**8-bit source mode `m`** (low 3 bits of the opcode):

| m | Mode | Syntax | Extra bytes |
| --- | --- | --- | --- |
| 0 | Other data register | `ADD A, B` / `ADD B, A` | 0 |
| 1 | Immediate | `ADD A, #n` | 1 |
| 2 | Absolute | `ADD A, [nn]` | 2 |
| 3 | Indirect X | `ADD A, [X]` | 0 |
| 4 | — | holds a 16-bit operation on D in rows 0–9 (§8); `[Y]` is written `[Y+0]` | — |
| 5 | Indexed X | `ADD A, [X+o]` | 1 |
| 6 | Indexed Y | `ADD A, [Y+o]` | 1 |
| 7 | Stack-relative | `ADD A, [SP+o]` | 1 |

**16-bit memory mode `M`** (2 bits): 0 `[nn]`, 1 `[X+o]`, 2 `[Y+o]`, 3 `[SP+o]`.

Offsets from X and Y are signed 8-bit (−128 to +127). **Offsets from SP are unsigned (0 to 255)**, in
every instruction that takes one (`[SP+o]` in both mode sets, `PUSH [SP+o]`, `LEA X, [SP+o]`): a byte
below SP is not the program's, since an interrupt may write it at any moment, so a negative offset from
SP would never be useful, and the unsigned reading doubles the frame one byte reaches. `[X]` with no
offset exists only for 8-bit accesses; 16-bit accesses write `[X+0]`. Y has no offset-free form: the
slots it had hold the 16-bit operations on D, and `[Y+0]` costs one byte more.

## 5. Instruction set

50 mnemonics (the 6502 has 56), all on one opcode page; `r` is A or B, `src` is any 8-bit mode from §4, `M` any 16-bit memory mode.

**8-bit data and arithmetic**

| Instruction | Operation |
| --- | --- |
| `LD r, src` | r ← src (`LD A, B` is the register move; `LD r, #0` clears) |
| `ST dst, r` | memory ← r (any memory mode, i.e. m = 2, 3, 5, 6, 7) |
| `ADD` / `ADC` `r, src` | r ← r + src (+ C) |
| `SUB r, src` | r ← r − src; every mode except `#n` |
| `SBC r, src` | r ← r − src − C |
| `AND` / `OR` / `XOR` `r, src` | bitwise |
| `CMP r, src` | flags from r − src, result discarded |
| `INC r`, `DEC r`, `NEG r`, `NOT r` | unary |
| `INC [SP+o]`, `DEC [SP+o]` | the byte in the frame stepped in place (a loop counter that needs no register) |
| `SHL r`, `SHR r` | shift; bit out goes to C |
| `SAR A` | arithmetic shift right of A alone; bit out goes to C |
| `ROL r`, `ROR r` | rotate through C |
| `DAA` | decimal adjust A after an `ADD` or `ADC` of two packed BCD bytes (below) |

There is no `SUB r, #n` (its slots hold `ADD X, X` and `ADD X, Y`): add the negated constant instead. `ADD A, #-5` subtracts 5, C then meaning carry rather than borrow; where the borrow is wanted, `SBC r, #n` gives it (`CLC` / `SBC B, #n` / …). Comparisons of one byte with a constant use `CMP r, #n`, and of D with one `CMP D, #nn`.

**`DAA`** corrects A after an `ADD` or `ADC` whose operands were packed BCD (two decimal digits a byte), using C, H and A's two nibbles:

```
lo = A & 0x0F            hi = A >> 4
c  = 0x06 if H or lo > 9, else 0
c |= 0x60 if C or hi > 9 or (hi > 8 and lo > 9)
A  = (A + c) & 0xFF
C  = C or (c & 0x60 != 0)
```

N and Z are set from the new A; V is cleared; H is left alone. Any other input is adjusted by the same
rule, so `DAA` is defined for every A, C and H; only after an `ADD` or `ADC` of BCD bytes is the
result a BCD sum. A chain of bytes is `ADD`, `DAA`, then `ADC`, `DAA` per byte (§9): `DAA` passes the
decimal carry on in C. Z is the last byte's alone, not sticky. BCD subtraction adds the ten's
complement (`0x99` − b, plus one), as on the 6800.

**16-bit**

| Instruction | Operation |
| --- | --- |
| `LD p, #nn` | p ∈ D, X, Y, SP |
| `LD p, M` / `ST M, p` | p ∈ D, X, Y |
| `MOV X, D`, `MOV Y, D`, `MOV D, X`, `MOV D, Y` | transfers |
| `MOV SP, X`, `MOV X, SP` | stack-pointer transfers |
| `LEA X, [SP+o]` | X ← SP + o, o unsigned 0–255 (the address of a local) |
| `ADD X, D` | X + D |
| `ADD X, X`, `ADD X, Y` | X + pointer (`ADD X, X` doubles X) |
| `ADD X, #nn`, `ADD Y, #nn`, `ADD SP, #nn` | add signed 16-bit constant (subtract = negative) |
| `INC X`, `DEC X`, `INC Y`, `DEC Y` | pointer step |
| `EXT X` | X ← 0xFFFF if A's bit 7 is set, else 0 (sign of D into X: widening to `long`) |

The address adder serves X, Y and SP and sets no flags (except Z on `INC`/`DEC`).

**16-bit data on D**

| Instruction | Operation |
| --- | --- |
| `ADD D, s` | D ← D + s; s is `#nn`, `[SP+o]` or `[X+o]` |
| `ADC D, [SP+o]` | D ← D + word + C |
| `SUB D, s` | D ← D − s; s is `[SP+o]` or `[X+o]` (a constant: `ADD D, #-k`) |
| `SBC D, s` | D ← D − s − C; s is `#nn` or `[SP+o]` |
| `CMP D, s` | flags from D − s; s is `#nn`, `[SP+o]` or `[X+o]` |
| `NEG D` | D ← 0 − D |
| `CLR D` | D ← 0 (the flags as `LD D, #0`, in one byte) |
| `SHL D`, `SHR D`, `SAR D` | shift D one bit; bit out goes to C |
| `ROL D`, `ROR D` | rotate D through C |

These are the 8-bit operations done on both bytes at once, low byte first, with the carry passed
between them: `ADD D, [SP+o]` is `ADD B, [SP+o]` / `ADC A, [SP+o+1]` in one instruction, and its
flags are those of the 16-bit result — N from bit 15, V the 16-bit signed overflow, C the carry or
borrow out of bit 15, Z for all sixteen bits (sticky on `ADC D` and `SBC D`, so a 32-bit chain
`ADD D` / `ADC D` or `CMP D` / `SBC D` leaves Z for the whole value). H is left alone. A word operand
is little-endian, as `LD D` reads it.

**Stack**

| Instruction | Operation |
| --- | --- |
| `PUSH p`, `POP p` | p ∈ D, X, Y, F (D pushes A then B; F is one byte) |
| `PUSH M` | push the word at M (`[nn]`, `[X+o]`, `[Y+o]`, `[SP+o]`), high byte first, so it lies on the stack as it lay in memory; `[SP+o]` is SP before the push |

**Control flow**

| Instruction | Operation |
| --- | --- |
| `JMP nn`, `CALL nn` | absolute |
| `JMP X`, `CALL X` | through X (jump tables, function pointers) |
| `JR o` + 12 conditional branches | signed 8-bit offset from the next instruction |
| `RET`, `RETI` | return from call / interrupt |
| `TRAP` | software interrupt through the TRAP vector |
| `EI`, `DI`, `HLT` | interrupt control (§7) |
| `CLC`, `SEC`, `NOP` | `NOP` is the one 1-byte instruction that changes nothing (`JR +0` is 2 bytes) |

**Conditional branches** (after `CMP a, b`):

| Branch | Taken when | Meaning |
| --- | --- | --- |
| `JZ` / `JNZ` | Z / !Z | a = b / a ≠ b |
| `JC` (`JLO`) / `JNC` (`JHS`) | C / !C | unsigned a < b / a ≥ b |
| `JLT` / `JGE` | N ≠ V / N = V | signed a < b / a ≥ b |
| `JGT` / `JLE` | !Z and N = V / Z or N ≠ V | signed a > b / a ≤ b |
| `JN` / `JNN` | N / !N | negative / non-negative |
| `JV` / `JNV` | V / !V | overflow / none |

Unsigned a > b and a ≤ b compare the other way round — `CMP b, a`, then `JC` / `JNC` — or, against
a constant k < 255, test a ≥ k + 1 / a < k + 1.

**Timing.** Every instruction takes **one cycle**, whatever its length, operation or addressing mode,
and the nominal clock is **300,000 cycles a second** — about the instructions a second a 1 MHz 6502
averaged. A program's time is therefore the count of instructions it executes; the hosted `clock`
service answers that count (`abi.md` § System calls). `b8emu` runs as fast as its host goes unless
`--realtime` or `--clock HZ` paces it (README § Running a program). How long an interrupt entry takes, how long a
machine waits in HLT, and bus timing are not defined (§10). The one cycle is the machine's
definition, not a claim about hardware: a part built in NMOS would take several bus cycles for most
instructions, as every microprocessor of the period did (§10, Hardware).

## 6. Flag effects

Arithmetic sets all four flags; logic, loads and INC/DEC leave C alone so they can sit inside a carry chain; address arithmetic and stores touch nothing. H belongs to `DAA` alone.

| Instructions | N | Z | V | C | H |
| --- | --- | --- | --- | --- | --- |
| `ADD` (8-bit) | • | • | • | • | • |
| `ADC` (8-bit) | • | sticky | • | • | • |
| `SUB CMP NEG`, and `ADD SUB CMP NEG` on D | • | • | • | • | – |
| `SBC`, and `ADC SBC` on D | • | sticky | • | • | – |
| `DAA` | • | • | 0 | set or kept (§5) | – |
| `INC DEC` (8-bit), also of `[SP+o]` | • | • | • | – | – |
| `AND OR XOR NOT` | • | • | 0 | – | – |
| `LD` into A, B, D, X, Y; `MOV` into D, X, Y; `EXT X`; `CLR D` | • | • | 0 | – | – |
| `SHL SHR SAR ROL ROR`, on a byte or on D | • | • | 0 | • | – |
| `INC DEC` of X, Y | – | • | – | – | – |
| `CLC` / `SEC` | – | – | – | 0 / 1 | – |
| `POP F`, `RETI` | restored | restored | restored | restored | restored |
| Everything else: `ST`, `PUSH` (any), `POP` (not F), `LEA`, anything writing SP, `ADD X/Y/SP, …`, jumps, calls, `NOP` | – | – | – | – | – |

• = set from result (N from bit 15 for D and X; after `EXT X`, N is A's bit 7 and Z its inverse), – = unchanged. Z on 16-bit `INC`/`DEC` makes `DEC X / JNZ loop` work; N and V are left alone because pointers are unsigned.

Sticky Z: Z ← Z AND (result = 0). A 16-bit compare `CMP B, …` / `SBC A, …` thus leaves Z set only when both bytes matched, so `JZ`/`JNZ` work on 16-bit equality, and `CMP D, …` / `SBC D, …` does the same for 32 bits. Start every chain with an instruction that sets Z normally (`ADD`, `SUB`, `CMP`, on a byte or on D).

`NEG r` is 0 − r: C (borrow) is set unless r was 0, and V is set only when r was 0x80.

## 7. Interrupts, TRAP and HLT

One maskable IRQ, one non-maskable NMI, one software TRAP, and a HLT that can wake without servicing.

- **IRQ** is sampled between instructions. If the line is asserted and I = 1: push PC, push F, clear I, load PC from `0xFFFE`.
- **NMI** is edge-triggered: each assertion of the NMI line latches one request, taken between instructions whatever I is, with the same entry through `0xFFF8`. The latch clears when the entry is made, so a line held asserted gives one interrupt; a new assertion during the handler is taken in turn (an NMI handler can be interrupted by the next NMI, not by IRQ, since entry clears I). When NMI and IRQ are both pending, NMI is taken first.
- **TRAP** does the same through `0xFFFA`, regardless of I. The pushed PC is the instruction after the TRAP, so a handler can read a following byte as a service number.
- **No reserved opcodes:** all 256 are defined, so there is no illegal-instruction case.
- **RETI** pops F (restoring I with it), then PC. It returns from IRQ, NMI and TRAP alike.
- **EI / DI** set and clear I at once (a `PUSH F` right after `EI` saves I = 1). The IRQ check is skipped for the one instruction after `EI`, so `EI / RETI` and `EI / HLT` cannot be interrupted in between by IRQ; NMI is not held back.
- **HLT** stops until the IRQ line is asserted or an NMI is latched. An NMI is always taken. For IRQ: if I = 1 the interrupt is taken; if I = 0 execution simply continues after HLT. This allows interrupt-free polling waits.

## 8. Opcode map

All 256 opcodes sit on one page with no prefixes, and every one is assigned. 174 follow a field rule (rows 0–9 less the 6 reassigned slots and the 20 of mode 4, row A, `C0–CB`, `D0–DB`); the other 82 are assigned individually. Mode 4's column (`x4`, `xC`) holds the 16-bit operations on D, each in the row of its 8-bit operation where it has one.

### Structure

| High nibble | Group | Low nibble |
| --- | --- | --- |
| `0` | `LD r, src` | bit 3 = r (0 A, 1 B); bits 2–0 = mode m (§4); in every row 0–9, m = 4 reassigned (below) |
| `1` | `ST dst, r` | same; m = 0, 1 reassigned (below) |
| `2` | `ADD r, src` | same |
| `3` | `ADC r, src` | same |
| `4` | `SUB r, src` | same; m = 1 reassigned (below) |
| `5` | `SBC r, src` | same |
| `6` | `AND r, src` | same |
| `7` | `OR r, src` | same |
| `8` | `XOR r, src` | same |
| `9` | `CMP r, src` | same |
| `A` | 8-bit unary | bit 3 = r; bits 2–0 = op |
| `B` | stack, pointer step, SP transfers | individual (below) |
| `C` | 16-bit loads | bits 3–2 = register; bits 1–0 = mode M |
| `D` | 16-bit stores, transfers | bits 3–2 = register; bits 1–0 = mode M |
| `E` | relative branches, misc | individual (below) |
| `F` | jumps, calls, misc | individual (below) |

Example: `0x2D` = `0010 1101` = ADD, B, mode 5 → `ADD B, [X+o]`.

### Individual assignments

| Opcode | Instruction | Bytes |
| --- | --- | --- |
| `10` / `11` / `18` / `19` | `PUSH [nn]` / `PUSH [X+o]` / `PUSH [Y+o]` / `PUSH [SP+o]` (slots of "ST r, other" and "ST r, #n": bits 3 and 0 = mode M) | 3, 2, 2, 2 |
| `41` / `49` | `ADD X, X` / `ADD X, Y` (slot of "SUB r, #n") | 1 |
| `04` / `0C` | `SHL D` / `ROL D` | 1 |
| `14` / `1C` | `SHR D` / `ROR D` | 1 |
| `24` / `2C` | `ADD D, [SP+o]` / `ADD D, #nn` | 2 / 3 |
| `34` / `3C` | `ADC D, [SP+o]` / `ADD D, [X+o]` | 2 |
| `44` / `4C` | `SUB D, [SP+o]` / `SUB D, [X+o]` | 2 |
| `54` / `5C` | `SBC D, [SP+o]` / `SBC D, #nn` | 2 / 3 |
| `64` / `6C` | `SAR D` / `CLR D` | 1 |
| `74` / `7C` | `INC [SP+o]` / `DEC [SP+o]` | 2 |
| `84` / `8C` | `CMP D, [X+o]` / `NEG D` | 2 / 1 |
| `94` / `9C` | `CMP D, [SP+o]` / `CMP D, #nn` | 2 / 3 |
| `A0–A7` | `INC DEC NOT NEG SHL SHR ROL ROR` on A | 1 |
| `A8–AF` | same on B | 1 |
| `B0–B3` | `PUSH D, X, Y, F` | 1 |
| `B4–B7` | `POP D, X, Y, F` | 1 |
| `B8` / `B9` | `INC X` / `INC Y` | 1 |
| `BA` / `BB` | `DEC X` / `DEC Y` | 1 |
| `BC` / `BD` | `MOV SP, X` / `MOV X, SP` | 1 |
| `BE` | `LEA X, [SP+o]` | 2 |
| `BF` | `NOP` | 1 |
| `C0–C3` / `C4–C7` / `C8–CB` | `LD D, M` / `LD X, M` / `LD Y, M` | 2–3 |
| `CC–CF` | `LD D, #nn` / `LD X, #nn` / `LD Y, #nn` / `LD SP, #nn` | 3 |
| `D0–D3` / `D4–D7` / `D8–DB` | `ST M, D` / `ST M, X` / `ST M, Y` | 2–3 |
| `DC–DF` | `MOV X, D` / `MOV Y, D` / `MOV D, X` / `MOV D, Y` | 1 |
| `E0` | `JR o` | 2 |
| `E1–EC` | `JZ JNZ JC JNC JN JNN JV JNV JLT JGE JGT JLE` | 2 |
| `ED` / `EE` | `SAR A` / `DAA` | 1 |
| `EF` | `HLT` | 1 |
| `F0` / `F1` | `JMP nn` / `CALL nn` | 3 |
| `F2` / `F3` | `JMP X` / `CALL X` | 1 |
| `F4` / `F5` | `RET` / `RETI` | 1 |
| `F6` | `TRAP` | 1 |
| `F7` / `F8` | `ADD X, D` / `EXT X` | 1 |
| `F9` / `FA` / `FB` | `ADD X, #nn` / `ADD Y, #nn` / `ADD SP, #nn` | 3 |
| `FC` / `FD` | `CLC` / `SEC` | 1 |
| `FE` / `FF` | `EI` / `DI` | 1 |

### Budget against the 6502

| Measure | This ISA | 6502 |
| --- | --- | --- |
| Opcode pages | 1 | 1 |
| Defined opcodes | 256 | 151 |
| Mnemonics | 50 | 56 |
| Addressing modes | 7 (8-bit) + 4 (16-bit) | 13 |
| Decode | 174 opcodes by a field rule; 82 individual | per-instruction subsets of modes, with gaps |
| Longest instruction | 3 bytes | 3 bytes |
| Data / pointer registers | A, B; X, Y (16-bit) | A; X, Y (8-bit) |

## 9. Example code

Short routines showing the common idioms.

**Block copy** — X = source, Y = destination, B = count (1–255):

```
copy:   LD   A, [X]
        ST   [Y+0], A
        INC  X
        INC  Y
        DEC  B
        JNZ  copy
        RET
```

**Table lookup** — A ← table[B]:

```
        LD   X, #table
        LD   A, #0      ; D = zero-extended B
        ADD  X, D
        LD   A, [X]
```

**Jump-table dispatch** — B = command 0–255:

```
        LD   A, #0
        SHL  D          ; D = B × 2
        LD   X, #handlers
        ADD  X, D
        LD   X, [X+0]
        JMP  X
```

**32-bit add** — c = a + b, all three in the frame (LD and ST leave C intact):

```
        LD   D, [SP+a]
        ADD  D, [SP+b]      ; low word
        ST   [SP+c], D
        LD   D, [SP+a+2]
        ADC  D, [SP+b+2]    ; high word, with the carry
        ST   [SP+c+2], D
```

**16 × 16 multiply** — p = the low 16 bits of x × y, shift-and-add from y's top bit, all in the frame
(y is used up; the count is a frame byte):

```
        CLR  D
        ST   [SP+p], D
        LD   B, #16
        ST   [SP+n], B
loop:   LD   D, [SP+p]
        SHL  D              ; p = 2p
        ST   [SP+p], D
        LD   D, [SP+y]
        SHL  D              ; C = y's top bit
        ST   [SP+y], D
        JNC  skip
        LD   D, [SP+p]
        ADD  D, [SP+x]      ; p = p + x
        ST   [SP+p], D
skip:   DEC  [SP+n]
        JNZ  loop
```

**4-digit BCD add** — c = a + b, each a packed BCD word (LD and ST leave C intact; DAA passes the decimal carry on):

```
        LD   A, [a]      ; low two digits
        ADD  A, [b]
        DAA
        ST   [c], A
        LD   A, [a+1]    ; high two digits
        ADC  A, [b+1]
        DAA
        ST   [c+1], A    ; C = carry out of the fourth digit
```

**Passing a local's value and address** — `f(x, &buf)` with `x` and `buf` in the caller's frame:

```
        LEA  X, [SP+200] ; &buf, 200 bytes up the frame
        PUSH X
        PUSH [SP+42]     ; x, at [SP+40] before the push above
        CALL f
        ADD  SP, #4
```

**C-style function** — `int add(int a, int b)`, arguments on the stack, result in D:

```
; caller
        LD   D, #4
        PUSH D          ; b
        LD   D, #3
        PUSH D          ; a
        CALL add
        ADD  SP, #4     ; drop arguments

; callee: [SP+0..1] = return address
add:    LD   D, [SP+2]  ; a
        ADD  D, [SP+4]  ; + b
        RET
```

**Linked-list walk** — X = first node, `next` at offset 2, null-terminated:

```
walk:   LD   X, [X+2]   ; sets Z when the pointer is null
        JNZ  walk
```

## 10. Deliberate omissions and open questions

**Omitted on purpose:** prefix pages, 16-bit logic on D, zero/direct page, divide, read-modify-write on memory but `INC`/`DEC` of a frame byte, auto-increment, register-offset and indirect addressing, banking, undocumented opcodes.

**The second revision and what decided it.** The first page was full, so the second revision traded
slots, measured twice: against what b8cc makes of yalibc (the default sysroot's `libc.b8a`: 469
compiled-C members, 97,412 instructions, static counts), which ranks what makes code small, and
against seven programs run under `b8emu --trace` (65 million executed instructions: integer and array
work, an expression interpreter, a hash table of words, 32-bit arithmetic, a float Mandelbrot, a
Life-and-sprites game loop, and printf), which ranks what makes code fast. The two rankings
disagreed, and the revision takes the top of both.

| Given up | Why it could go |
| --- | --- |
| `CLR A`, `CLR B` | `LD r, #0` sets the same flags; 1,537 of the 3,566 were `CLR B / CLR A`, now one `LD D, #0` |
| `ADD Y, X`, `ADD Y, Y`, `ADD Y, D` | used nowhere, compiled or hand-written |
| `EXG A, B` | used nowhere |
| `JHI`, `JLS` | 4 compiled uses each and three in `_sbrk`; the reversed compare or k + 1 does the same |
| `SAR B` | used nowhere (a value is held in all of D, so a signed shift is `SAR A / ROR B`) |
| `[Y]` without an offset (20 slots) | 127 compiled uses, 298 executed in the first program traced; `[Y+0]` is one byte more |

| Taken | Static: what it removes from yalibc | Executed: share removed (each program weighed alike) |
| --- | --- | --- |
| 16-bit `ADD`/`ADC`/`SUB`/`SBC`/`CMP` on D | about 1,550 byte pairs (1.6%) | **6.1%** (1.4–8.9%), the first item in every integer program |
| `INC`/`DEC [SP+o]` | about 300 (0.3%) | **3.5%** (0–8.8%), loop counters kept in the frame |
| `SHL D`, `ROL D`, `SHR D`, `SAR D`, `ROR D` | 337 `SHL B / ROL A`, 416 `SAR A / ROR B` | **2.2%** (0.1–4.9%) for `SHL D` alone |
| `[SP+o]` unsigned | 2,166 of the 2,890 `MOV X, SP / ADD X, #n` pairs reached a frame offset of 128–255 | 0.6% |
| `PUSH M` | `LD D, M / PUSH D`, 9,854 pairs (arguments and the words of a `long long` or `double`) | 0.5% |
| `LEA X, [SP+o]` | the other 724 `MOV X, SP / ADD X, #n` pairs (a local's address) | 0.2% |
| `EXT X` | 386 `LD X, #0 / OR A, #0 / JNN / DEC X` widenings | 0.2% |
| `NEG D` | 16-bit negation, three instructions | the sign fixes of the signed divides |
| `CLR D` | the 1,537 `CLR B / CLR A` pairs in one byte, not `LD D, #0`'s three | 0.4% |
| `SBC r, #n` | back in its field-rule slot: borrow-sense arithmetic with a constant | — |
| `DAA` (with H) and NMI | every mid-70s microprocessor had them; NMI takes no opcode | — |

The static items remove about 17,500 of yalibc's 97,412 instructions (18%) before the 16-bit operations
on D are counted, the unsigned offset alone about 4,200 with no opcode at all. `JV` and `JNV` stay:
the 6502 and 6800 had them, b8cc never needs them, and an interpreter's overflow check does. `NOP`
stays (the one 1-byte instruction that changes nothing), and so does `ADD Y, #nn`, which shifts the
soft-float frame pointer while X carries an argument. Most of the time the traced programs spent was
in the runtime's divide (`__udiv16`, 54% of everything executed) and float multiply; the divide has
no instruction of its own, as on every 8-bit processor of the period, and is faster by its algorithm
and by the compiler dividing by a constant without it.

**Hardware.** Bitty8 is meant to be buildable in 1975. Every instruction is a sequence of machine
cycles over what an NMOS part of 1975 has anyway — one 8-bit ALU with a shifter, the 16-bit address
adder, a 16-bit temporary latch, and a decode PLA — and nothing is duplicated to make one instruction
one cycle (that is the emulator's definition, §5 Timing). The sequencing is hardwired, as the 6502's,
6800's and 8080's was: a cycle counter and the PLA, whose terms match an opcode pattern in a cycle and
drive the datapath, with no microcode store and no loop inside an instruction. The 16-bit operations
on D are two passes through the 8-bit ALU with the carry latched between them, as the 8080 (1974)
does its 16-bit `DAD`. `PUSH M`, `INC/DEC [SP+o]` and `NEG D` are reads into the temporary latch
followed by work the machine already does. `DAA` is a nibble comparator and a constant adder on the
ALU's input, H a flip-flop, NMI an edge latch. There is no multiply or divide instruction, as there
was none on any 8-bit processor of 1975. Estimated in depletion-load NMOS:

| Part | Transistors |
| --- | --- |
| The first revision | about 5,000–6,500 |
| H, `DAA`, NMI, `PUSH M`, `LEA`, `EXT X` | about 300–450 |
| 16-bit operations on D (carry latch, sequencing), `INC/DEC [SP+o]` | about 200–350 |
| The larger decode PLA (82 individual opcodes against 62) | about 300–600 |
| **Revision 2** | **about 5,800–7,900** |

That is at or above the largest 8-bit parts of 1974–75 — the 8080 (about 4,500–6,000), the 6800
(about 4,100), the 6502 (about 3,500) — and under the Z80 of 1976 (about 8,500), which shipped in a
plastic package near a watt; an NMOS part's static power grows with its count of load devices, so
Bitty8 sits at or under the Z80's. Its cost in 1975 is a die of the 8080's class or somewhat more,
priced like the 6800 and 8080 rather than the 6502's $25.

**Revision 2 is frozen** (2026-12-08). Every opcode is assigned and none is spare; the bar is a part
buildable in NMOS in 1975, each instruction a hardwired sequence over the datapath above. A change to
the instruction set is a new revision, decided by the same two measurements — what it removes from
yalibc's code and from executed code — and by that bar, not an addition made in passing.

**Open questions:**

- [x] `[X+B]` / `[Y+B]` as 8-bit modes: not in revision 2 (no mode bit or slot is free).
- [x] `SHL` setting V (N XOR C): not in revision 2; `SHL` clears V as every shift does.
- [x] The page was full; the second revision's trades are above.
- [x] `HLT` stays at `EF`, the end of the branch row, with `SAR A` and `DAA` beside it in the slots `JHI` and `JLS` left.
- [x] Cycle counts: one cycle per instruction at a nominal 300,000 cycles a second (§5, Timing).
- [ ] Bus timing, and the cycles of an interrupt entry and of a wait in HLT, are not yet defined.
