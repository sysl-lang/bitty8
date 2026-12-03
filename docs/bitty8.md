# Bitty8

The instruction set architecture. The toolchain's conventions are in `abi.md` (the C ABI),
`object-format.md` (objects, archives, linking), `runtime.md` (compiler helpers) and `libc.md`.

## 1. Design goals

An 8-bit ISA simpler and more regular than the 6502, able to host operating systems, compilers, interpreters, games and embedded code.

- Regular encoding: the high nibble of an opcode names the operation, the low nibble names register and addressing mode.
- Minimal hardware: one ALU, one addressing-mode decoder shared by all memory instructions.
- Orthogonality: every 8-bit ALU op accepts every source mode; X and Y are interchangeable everywhere.
- Efficient multi-byte arithmetic: byte-wise carry chains (ADC, SBC, ROL, ROR).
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

**F layout** (bits 5–7 read as 0, writes ignored):

| Bit | Flag | Meaning |
| --- | --- | --- |
| 0 | C | Carry out of addition; **borrow** out of subtraction (set when the unsigned result went below zero) |
| 1 | Z | Result zero. **Sticky on ADC and SBC:** Z stays set only if it was already set and this byte is zero, so a multi-byte chain leaves Z for the whole value |
| 2 | V | Signed overflow |
| 3 | N | Result's top bit (bit 7, or bit 15 for 16-bit) |
| 4 | I | Interrupts enabled |

Because I lives in F, `PUSH F`, `POP F`, interrupt entry and `RETI` save and restore the interrupt state with the flags.

## 3. Memory model, stack, vectors and reset

A flat 64 KB little-endian space; the stack grows down in ordinary memory, and three vectors sit at the top.

- 16-bit words are stored low byte first. `LD D, [nn]` loads B from `nn` and A from `nn+1`.
- Memory-mapped I/O; no banking, no zero page.
- **Push** = decrement SP, then write. SP always points at the last byte pushed.
- A 16-bit push writes the high byte first, so the word sits little-endian in memory: after `PUSH X`, `[SP+0]` is XL and `[SP+1]` is XH, and `LD X, [SP+0]` reads it back.
- `CALL` pushes the address of the next instruction; `RET` pops it.

| Vector | Address (little-endian word) |
| --- | --- |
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
| 4 | Indirect Y | `ADD A, [Y]` | 0 |
| 5 | Indexed X | `ADD A, [X+o]` | 1 |
| 6 | Indexed Y | `ADD A, [Y+o]` | 1 |
| 7 | Stack-relative | `ADD A, [SP+o]` | 1 |

**16-bit memory mode `M`** (2 bits): 0 `[nn]`, 1 `[X+o]`, 2 `[Y+o]`, 3 `[SP+o]`.

Offsets `o` are signed 8-bit (−128 to +127). `[X]` with no offset exists only for 8-bit accesses; 16-bit accesses write `[X+0]`.

## 5. Instruction set

50 mnemonics (the 6502 has 56), all on one opcode page; `r` is A or B, `src` is any 8-bit mode from §4, `M` any 16-bit memory mode.

**8-bit data and arithmetic**

| Instruction | Operation |
| --- | --- |
| `LD r, src` | r ← src (`LD A, B` is the register move) |
| `ST dst, r` | memory ← r (any memory mode, i.e. m = 2–7) |
| `ADD` / `ADC` `r, src` | r ← r + src (+ C) |
| `SUB` / `SBC` `r, src` | r ← r − src (− C); every mode except `#n` |
| `AND` / `OR` / `XOR` `r, src` | bitwise |
| `CMP r, src` | flags from r − src, result discarded |
| `INC r`, `DEC r`, `NEG r`, `NOT r`, `CLR r` | unary |
| `SHL r`, `SHR r`, `SAR r` | shift; bit out goes to C |
| `ROL r`, `ROR r` | rotate through C |
| `EXG A, B` | swap A and B (byte-swaps D) |

There is no subtract-immediate: add the negated constant instead. `ADD A, #-5` subtracts 5, and `ADD B, #lo(-k)` / `ADC A, #hi(-k)` subtracts a 16-bit k. The result is identical; C then means carry rather than borrow. Comparisons with a constant use `CMP r, #n`.

**16-bit**

| Instruction | Operation |
| --- | --- |
| `LD p, #nn` | p ∈ D, X, Y, SP |
| `LD p, M` / `ST M, p` | p ∈ D, X, Y |
| `MOV X, D`, `MOV Y, D`, `MOV D, X`, `MOV D, Y` | transfers |
| `MOV SP, X`, `MOV X, SP` | stack-pointer transfers |
| `ADD X, D`, `ADD Y, D` | pointer + D |
| `ADD X, X`, `ADD X, Y`, `ADD Y, X`, `ADD Y, Y` | pointer + pointer (`ADD X, X` doubles X) |
| `ADD X, #nn`, `ADD Y, #nn`, `ADD SP, #nn` | add signed 16-bit constant (subtract = negative) |
| `INC X`, `DEC X`, `INC Y`, `DEC Y` | pointer step |

The 16-bit adder serves only address arithmetic on X, Y and SP, and sets no flags (except Z on `INC`/`DEC`). There is no 16-bit data arithmetic on D: it is done a byte at a time, `ADD B, …` then `ADC A, …` (§9).

**Stack**

| Instruction | Operation |
| --- | --- |
| `PUSH p`, `POP p` | p ∈ D, X, Y, F (D pushes A then B; F is one byte) |

**Control flow**

| Instruction | Operation |
| --- | --- |
| `JMP nn`, `CALL nn` | absolute |
| `JMP X`, `CALL X` | through X (jump tables, function pointers) |
| `JR o` + 14 conditional branches | signed 8-bit offset from the next instruction |
| `RET`, `RETI` | return from call / interrupt |
| `TRAP` | software interrupt through the TRAP vector |
| `EI`, `DI`, `HLT` | interrupt control (§7) |
| `CLC`, `SEC`, `NOP` | |

**Conditional branches** (after `CMP a, b`):

| Branch | Taken when | Meaning |
| --- | --- | --- |
| `JZ` / `JNZ` | Z / !Z | a = b / a ≠ b |
| `JC` (`JLO`) / `JNC` (`JHS`) | C / !C | unsigned a < b / a ≥ b |
| `JHI` / `JLS` | !C and !Z / C or Z | unsigned a > b / a ≤ b |
| `JLT` / `JGE` | N ≠ V / N = V | signed a < b / a ≥ b |
| `JGT` / `JLE` | !Z and N = V / Z or N ≠ V | signed a > b / a ≤ b |
| `JN` / `JNN` | N / !N | negative / non-negative |
| `JV` / `JNV` | V / !V | overflow / none |

**Timing.** Every instruction takes **one cycle**, whatever its length, operation or addressing mode,
and the nominal clock is **300,000 cycles a second** — about the instructions a second a 1 MHz 6502
averaged. A program's time is therefore the count of instructions it executes; the hosted `clock`
service answers that count (`abi.md` § System calls). How long an interrupt entry takes, how long a
machine waits in HLT, and bus timing are not defined (§10).

## 6. Flag effects

Arithmetic sets all four flags; logic, loads and INC/DEC leave C alone so they can sit inside a carry chain; address arithmetic and stores touch nothing.

| Instructions | N | Z | V | C |
| --- | --- | --- | --- | --- |
| `ADD SUB CMP NEG` | • | • | • | • |
| `ADC SBC` | • | sticky | • | • |
| `INC DEC` (8-bit) | • | • | • | – |
| `AND OR XOR NOT` | • | • | 0 | – |
| `LD` into A, B, D, X, Y; `MOV` into D, X, Y | • | • | 0 | – |
| `CLR` | 0 | 1 | 0 | – |
| `SHL SHR SAR ROL ROR` | • | • | 0 | • |
| `INC DEC` of X, Y | – | • | – | – |
| `CLC` / `SEC` | – | – | – | 0 / 1 |
| `POP F`, `RETI` | restored | restored | restored | restored |
| Everything else: `ST`, `EXG`, `PUSH`, `POP` (not F), anything writing SP, `ADD X/Y/SP, …`, jumps, calls | – | – | – | – |

• = set from result, – = unchanged. Z on 16-bit `INC`/`DEC` makes `DEC X / JNZ loop` work; N and V are left alone because pointers are unsigned.

Sticky Z: Z ← Z AND (result = 0). A 16-bit compare `CMP B, …` / `SBC A, …` thus leaves Z set only when both bytes matched, so `JZ`/`JNZ` work on 16-bit equality. Start every chain with an instruction that sets Z normally (`ADD`, `SUB`, `CMP`).

`NEG r` is 0 − r: C (borrow) is set unless r was 0, and V is set only when r was 0x80.

## 7. Interrupts, TRAP and HLT

One maskable IRQ, one software TRAP, and a HLT that can wake without servicing.

- **IRQ** is sampled between instructions. If the line is asserted and I = 1: push PC, push F, clear I, load PC from `0xFFFE`.
- **TRAP** does the same through `0xFFFA`, regardless of I. The pushed PC is the instruction after the TRAP, so a handler can read a following byte as a service number.
- **No reserved opcodes:** all 256 are defined, so there is no illegal-instruction case.
- **RETI** pops F (restoring I with it), then PC.
- **EI / DI** set and clear I at once (a `PUSH F` right after `EI` saves I = 1). The interrupt check is skipped for the one instruction after `EI`, so `EI / RETI` and `EI / HLT` cannot be interrupted in between.
- **HLT** stops until the IRQ line is asserted. If I = 1 the interrupt is taken; if I = 0 execution simply continues after HLT. This allows interrupt-free polling waits.

## 8. Opcode map

All 256 opcodes sit on one page with no prefixes, and every one is assigned. 192 follow a field rule (rows 0–9 less the 8 reassigned slots, row A, `C0–CB`, `D0–DB`); the other 64 are assigned individually.

### Structure

| High nibble | Group | Low nibble |
| --- | --- | --- |
| `0` | `LD r, src` | bit 3 = r (0 A, 1 B); bits 2–0 = mode m (§4) |
| `1` | `ST dst, r` | same; m = 0, 1 reassigned (below) |
| `2` | `ADD r, src` | same |
| `3` | `ADC r, src` | same |
| `4` | `SUB r, src` | same; m = 1 reassigned (below) |
| `5` | `SBC r, src` | same; m = 1 reassigned (below) |
| `6` | `AND r, src` | same |
| `7` | `OR r, src` | same |
| `8` | `XOR r, src` | same |
| `9` | `CMP r, src` | same |
| `A` | 8-bit unary | bit 3 = r; bits 2–0 = op |
| `B` | stack, pointer step, SP transfers | individual (below) |
| `C` | 16-bit loads | bits 3–2 = register; bits 1–0 = mode M |
| `D` | 16-bit stores, transfers | bits 3–2 = register; bits 1–0 = mode M |
| `E` | relative branches | condition |
| `F` | jumps, calls, misc | individual (below) |

Example: `0x2D` = `0010 1101` = ADD, B, mode 5 → `ADD B, [X+o]`.

### Individual assignments

| Opcode | Instruction | Bytes |
| --- | --- | --- |
| `10` / `18` | `CLR A` / `CLR B` (slot of "ST r, other") | 1 |
| `11` / `19` | `SAR A` / `SAR B` (slot of "ST r, #n") | 1 |
| `41` / `49` | `ADD X, X` / `ADD X, Y` (slot of "SUB r, #n") | 1 |
| `51` / `59` | `ADD Y, X` / `ADD Y, Y` (slot of "SBC r, #n") | 1 |
| `A0–A7` | `INC DEC NOT NEG SHL SHR ROL ROR` on A | 1 |
| `A8–AF` | same on B | 1 |
| `B0–B3` | `PUSH D, X, Y, F` | 1 |
| `B4–B7` | `POP D, X, Y, F` | 1 |
| `B8` / `B9` | `INC X` / `INC Y` | 1 |
| `BA` / `BB` | `DEC X` / `DEC Y` | 1 |
| `BC` / `BD` | `MOV SP, X` / `MOV X, SP` | 1 |
| `BE` | `EXG A, B` | 1 |
| `BF` | `NOP` | 1 |
| `C0–C3` / `C4–C7` / `C8–CB` | `LD D, M` / `LD X, M` / `LD Y, M` | 2–3 |
| `CC–CF` | `LD D, #nn` / `LD X, #nn` / `LD Y, #nn` / `LD SP, #nn` | 3 |
| `D0–D3` / `D4–D7` / `D8–DB` | `ST M, D` / `ST M, X` / `ST M, Y` | 2–3 |
| `DC–DF` | `MOV X, D` / `MOV Y, D` / `MOV D, X` / `MOV D, Y` | 1 |
| `E0` | `JR o` | 2 |
| `E1–EE` | `JZ JNZ JC JNC JN JNN JV JNV JLT JGE JGT JLE JHI JLS` | 2 |
| `EF` | `HLT` | 1 |
| `F0` / `F1` | `JMP nn` / `CALL nn` | 3 |
| `F2` / `F3` | `JMP X` / `CALL X` | 1 |
| `F4` / `F5` | `RET` / `RETI` | 1 |
| `F6` | `TRAP` | 1 |
| `F7` / `F8` | `ADD X, D` / `ADD Y, D` | 1 |
| `F9` / `FA` / `FB` | `ADD X, #nn` / `ADD Y, #nn` / `ADD SP, #nn` | 3 |
| `FC` / `FD` | `CLC` / `SEC` | 1 |
| `FE` / `FF` | `EI` / `DI` | 1 |

### Budget against the 6502

| Measure | This ISA | 6502 |
| --- | --- | --- |
| Opcode pages | 1 | 1 |
| Defined opcodes | 256 | 151 |
| Mnemonics | 50 | 56 |
| Addressing modes | 8 (8-bit) + 4 (16-bit) | 13 |
| Decode | 192 opcodes by a field rule; 64 individual | per-instruction subsets of modes, with gaps |
| Longest instruction | 3 bytes | 3 bytes |
| Data / pointer registers | A, B; X, Y (16-bit) | A; X, Y (8-bit) |

## 9. Example code

Short routines showing the common idioms.

**Block copy** — X = source, Y = destination, B = count (1–255):

```
copy:   LD   A, [X]
        ST   [Y], A
        INC  X
        INC  Y
        DEC  B
        JNZ  copy
        RET
```

**Table lookup** — A ← table[B]:

```
        LD   X, #table
        CLR  A          ; D = zero-extended B
        ADD  X, D
        LD   A, [X]
```

**Jump-table dispatch** — B = command 0–255:

```
        CLR  A
        SHL  B          ; D = B × 2, carry into A
        ROL  A
        LD   X, #handlers
        ADD  X, D
        LD   X, [X+0]
        JMP  X
```

**32-bit add** — c = a + b (LD and ST leave C intact):

```
        LD   D, [a]
        ADD  B, [b]      ; low byte
        ADC  A, [b+1]
        ST   [c], D
        LD   D, [a+2]
        ADC  B, [b+2]
        ADC  A, [b+3]
        ST   [c+2], D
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
        ADD  B, [SP+4]  ; + b, low byte
        ADC  A, [SP+5]  ; high byte
        RET
```

**Linked-list walk** — X = first node, `next` at offset 2, null-terminated:

```
walk:   LD   X, [X+2]   ; sets Z when the pointer is null
        JNZ  walk
```

## 10. Deliberate omissions and open questions

**Omitted on purpose:** prefix pages, 16-bit data arithmetic on D, zero/direct page, decimal arithmetic, multiply and divide, read-modify-write on memory, auto-increment, register-offset and indirect addressing, NMI, banking, undocumented opcodes.

**Open questions:**

- [ ] The page is full, so any addition displaces something. Remaining candidates to give up a slot: `EXG A, B`; `ADD Y, #nn`; `NOP` (`JR +0` is a 2-byte NOP).
- [ ] Is 16-bit data arithmetic (e.g. `ADD D, [SP+o]`) worth some of those slots for C code? The adder exists; only opcode space and flag logic are needed.
- [ ] Add `[X+B]` / `[Y+B]` as 8-bit modes? That needs a fourth mode bit or replacing `[X]`/`[Y]`.
- [ ] Should `SHL` set V (N XOR C) to detect signed overflow when doubling?
- [ ] `HLT` sits at `EF`, the end of the branch row, for lack of space in row F. Acceptable?
- [x] Cycle counts: one cycle per instruction at a nominal 300,000 cycles a second (§5, Timing).
- [ ] Bus timing, and the cycles of an interrupt entry and of a wait in HLT, are not yet defined.
