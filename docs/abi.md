# Bitty8 C ABI

How compiled C code lays out data, calls functions and uses registers. The compiler (`cc`), the
runtime (`runtime.md`) and the C library (`libc.md`) all follow it. ISA: `bitty8.md`.

## Data types

| C type | Size (bytes) | Notes |
| --- | --- | --- |
| `char` | 1 | **unsigned** |
| `signed char` | 1 | |
| `short`, `int` | 2 | |
| `long` | 4 | not in compiler Stage A, which refuses it with a diagnostic (never a 16-bit `long`) |
| `long long` | — | not supported |
| `float` | 4 | IEEE single precision, after `long`; software runtime (`runtime.md`) |
| `double` | — | not supported; refused with a diagnostic |
| pointers | 2 | data and function pointers alike |
| `size_t` / `ptrdiff_t` | 2 | `unsigned int` / `int` |
| `_Bool` | 1 | |

- Byte order is little-endian: the low byte is at the lower address.
- Every type has alignment 1. Struct members are laid out in order with no padding, and
  `sizeof` a struct is the sum of its members.
- `int` arithmetic wraps at 16 bits; signed overflow is still undefined behaviour to the compiler.

## Registers

| Register | Role across a call |
| --- | --- |
| A, B (= D) | caller-saved; return value |
| X | caller-saved; high word of a `long` return value |
| Y | **callee-saved** (free for register variables or a frame pointer) |
| SP | preserved (the caller removes its own arguments) |
| F | caller-saved; the I bit is never changed by a normal function |

## Stack and frames

- The stack grows down; SP points at the last byte pushed (`bitty8.md` §3).
- There is no frame pointer by default. The compiler tracks SP's offset and addresses locals and
  arguments as `[SP+o]`. Offsets reach 127 bytes; beyond that, form an address with
  `MOV X, SP` / `ADD X, #off` and use `[X+o]`.
- A function reserves its locals with `ADD SP, #-n` and releases them with `ADD SP, #n`.

## Calls

- Arguments are pushed **right to left**, so the first argument is at the lowest address. On
  entry, `[SP+0..1]` is the return address and the first argument starts at `[SP+2]`.
- Each argument occupies at least 2 bytes, because pushes are 16-bit. A `char` travels as an
  `int` (its value in the low byte, which sits at the lower address). A `long` takes 4 bytes,
  low word first. A struct passed by value is copied onto the stack, rounded up to an even size.
- The **caller** removes the arguments (`ADD SP, #n`).
- **Variadic arguments always go on the stack**, even if a later register convention passes
  named arguments in registers (the rule Apple uses on ARM64). `va_list` is a pointer into the
  caller's argument area; `va_start`, `va_arg` and `va_end` are compiler builtins exposed by
  `stdarg.h`. The compiler applies the default promotions (`char` and `short` become `int`) and
  requires a prototype for every variadic call. With no `double`, a `float` travels as 4 bytes
  unpromoted (a documented deviation from standard C: `printf`'s `%f` expects a `float`).
- Return values:
  - `char`, `int`, pointers: in D. A `char` result is zero- or sign-extended to the full D.
  - `long`: low word in D, high word in X.
  - struct: the caller passes a hidden pointer to the result space as an extra first argument
    (pushed last); the callee fills it and returns the pointer in D.

Example — `long f(int a, char b)` called as `f(1, 2)`:

```
        LD   D, #2
        PUSH D          ; b
        LD   D, #1
        PUSH D          ; a
        CALL f          ; result: D = low word, X = high word
        ADD  SP, #4
```

## Comparisons

16-bit compares need no helper. With sticky Z (`bitty8.md` §6), `CMP B, lo` then `SBC A, hi`
leaves all four flags right for the 16-bit result, so every conditional branch works. `SBC`
writes A, so the compiler compares a disposable copy.

Against a constant there is no `SBC r, #n`. Equality uses `CMP B, #lo` / `JNZ` / `CMP A, #hi`.
Ordering adds the negated constant (`ADD B, #lo(-k)` / `ADC A, #hi(-k)`): Z is still right, and
C is inverted (C = 1 means D ≥ k unsigned, for k ≠ 0).

## Runtime helpers

Operations the ISA lacks (multiply, divide, variable shifts) are calls to `__`-prefixed helpers
with a **register** convention, not the stack convention above. See `runtime.md`. Helpers
preserve Y like any function.

## Symbols

- C names are used unchanged in assembly and objects: `main`, `printf`. No leading underscore.
  A C name that is also a register name — `a`, `b`, `d`, `x`, `y`, `sp`, `f`, in any case — is
  written in parentheses in assembly, `CALL (f)`, `[(x)]`, so the assembler reads it as the symbol
  (`asm.md` § Operands); the symbol itself is still `f`.
- Names starting with `__` are reserved for the runtime, the linker and the C library.
- `static` functions and variables are local symbols.

## System calls

`TRAP` followed by one service byte (`bitty8.md` §7). The trap handler skips the service byte
on return. All registers are preserved except the result.

| Service | Name | In | Out |
| --- | --- | --- | --- |
| 0 | exit | D = status | does not return |
| 1 | putchar | B = character | — |
| 2 | getchar | — | D = character, or −1 at end of input |
| 3 | write | X = buffer, D = length | — |

The emulator implements these itself in hosted mode (no TRAP handler needed in the program). On
hardware, a TRAP handler at the vector implements them over memory-mapped devices.

## Interrupt handlers

IRQ entry saves only PC and F. A handler written in C is marked `__interrupt`; the compiler then
saves and restores every register it uses (A, B, X, Y) and returns with `RETI`.
