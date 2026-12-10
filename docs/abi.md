# Bitty8 C ABI

How compiled C code lays out data, calls functions and uses registers. The compiler (`cc`), the
runtime (`runtime.md`) and the C library (`libc.md`) all follow it. ISA: `bitty8.md`.

## Data types

| C type | Size (bytes) | Notes |
| --- | --- | --- |
| `char` | 1 | **unsigned** by default; signed under `b8cc -fsigned-char` |
| `signed char` | 1 | |
| `short`, `int` | 2 | |
| `long` | 4 | little-endian like every word: the low word at the lower address |
| `long long` | 8 | little-endian, low word first; `unsigned long long` alike |
| `float` | 4 | IEEE 754 binary32, little-endian: the sign and exponent in the high word; software runtime (`runtime.md` § Soft float) |
| `double` | 8 | IEEE 754 binary64, little-endian, low word first |
| `long double` | 8 | binary64, the same format as `double`, as clang has it for MSP430; still a type of its own |
| pointers | 2 | data and function pointers alike |
| `size_t` / `ptrdiff_t` | 2 | `unsigned int` / `int` |
| `wchar_t` | 2 | `unsigned int`: the unsigned type 16 bits wide, as avr-gcc's `wchar_t` is 16 bits; UTF-16, a wide string's code units each little-endian and its terminator a zero unit |
| `wint_t` | 2 | `unsigned int`: it holds every `wchar_t` and is unchanged by the default argument promotions (C99 §7.24.1p2); 0xFFFF, a noncharacter, is left for a `WEOF`. `wchar.h` and `wctype.h` declare it, `__WINT_TYPE__` and `stdint.h`'s `WINT_MIN`/`WINT_MAX` name it |
| `_Bool` | 1 | |

- Byte order is little-endian: the low byte is at the lower address.
- Every type has alignment 1. Struct members are laid out in order with no padding, and
  `sizeof` a struct is the sum of its members.
- `int` arithmetic wraps at 16 bits; signed overflow is still undefined behaviour to the compiler.
- Whether plain `char` is signed is a choice, as it is for gcc and clang: unsigned unless a unit is
  compiled with `-fsigned-char`. Plain `char` stays a type of its own (C99 §6.2.5p15) with the values
  of `unsigned char` or of `signed char`; the choice changes what a `char` promotes to, a character
  constant's value (`'\xff'` is 255 or -1), a plain `char` bit-field's sign, and `limits.h`'s
  `CHAR_MIN` and `CHAR_MAX` (which follow `__CHAR_UNSIGNED__`, predefined when it is unsigned). The
  layout and the calling convention are the same either way, so units compiled each way link
  together; the C library is built unsigned and answers the same under either (`cc.md` § The
  target). These sizes and choices are the compiler's target description (`cc.md` § The target).
- `b8cc -mint32` makes `int` 32 bits, with `size_t` and `ptrdiff_t` `unsigned short` and `short`:
  § The 32-bit int. The table above is the default, `-mint16`.
- `b8cc -mdouble=32` makes `double` and `long double` binary32, four bytes, passed and returned as a
  `float` is: § The 32-bit double. The table above is the default, `-mdouble=64`.
- Floating arithmetic rounds to nearest, ties to even, in the type of its operands
  (`FLT_EVAL_METHOD` 0): `float` arithmetic is done in `float`. There is no other rounding mode and
  no exception flag, so there is no `fenv.h`. Subnormals, signed zeros and infinities are IEEE's;
  every NaN an operation makes is the **canonical quiet NaN**, `0x7FC00000` or
  `0x7FF8000000000000` (sign clear, no payload), whatever NaN it was given. Negation, which is a
  sign flip, is the one operation that keeps a NaN's bits.

## Registers

| Register | Role across a call |
| --- | --- |
| A, B (= D) | caller-saved; return value |
| X | caller-saved; high word of a `long` or `float` return value |
| Y | **callee-saved** (free for register variables or a frame pointer) |
| SP | preserved (the caller removes its own arguments) |
| F | caller-saved; the I bit is never changed by a normal function |

## Stack and frames

- The stack grows down; SP points at the last byte pushed (`bitty8.md` §3).
- There is no frame pointer by default. The compiler tracks SP's offset and addresses locals and
  arguments as `[SP+o]`. An offset from SP is unsigned and reaches 255 bytes (`bitty8.md` §4), a
  word's first byte at most 255; beyond that, form an address with `MOV X, SP` / `ADD X, #off` and
  use `[X+o]`. The address of a local within reach is `LEA X, [SP+o]`.
- A function reserves its locals with `ADD SP, #-n` and releases them with `ADD SP, #n`.
- **A function that makes a variable-length array (C99 §6.7.5.2) uses Y as a frame pointer**, and
  only such a function: every other one is laid out as above. Y is callee-saved, so it is pushed
  first: `PUSH Y`, `ADD SP, #-n`, then `MOV X, SP` / `MOV D, X` / `MOV Y, D`, so Y holds the frame's
  lowest address. Locals and the compiler's frame temporaries are `[Y+o]`, and the arguments
  `[Y+n+4+o]` (the saved Y and the return address between); past 127 bytes, `LD X, #off` /
  `ADD X, Y` and `[X+o]`. A temporary is still pushed and read at `[SP+o]`.
- Such an array is made where its declaration is reached: SP as it is is kept in a frame word, the
  array's size in bytes is computed, SP moves down by it (`MOV X, SP` / `ADD X, D` / `MOV SP, X`), and
  the new SP, the array's address, is kept in another frame word. Each size a variable-length array
  type reads is kept in the frame too, as the size in bytes of the array type it gives the length of.
  Where the array's scope ends — its block's end, and a `break`, `continue` or `goto` that leaves
  it — SP is set back from the word kept before the first array of that scope, so one declared in a
  loop's body takes the same bytes on every pass. The way out sets SP from Y (`LD X, #0` /
  `ADD X, Y` / `MOV SP, X`), then `ADD SP, #n`, `POP Y`, `RET`; a `long` or `float` result's high
  word waits in a frame word at `[Y+0]` meanwhile, since X carries SP there.
- The arrays lie between the frame and the temporaries, so nothing else moves. Nothing checks an
  array's size against the room below SP: `_sbrk`'s 256 bytes (§ Stubs) are the margin it keeps
  between the break and SP *at the call*, and an array made afterwards may take them and more, as any
  deeper call or larger frame may — a stack that reaches the heap is undefined behaviour, which C
  gives no way to report. A program that makes large arrays after growing the heap raises
  `sbrk_margin` (`libc.md` § Configuration) by the most it makes.

## Calls

- Arguments are pushed **right to left**, so the first argument is at the lowest address. On
  entry, `[SP+0..1]` is the return address and the first argument starts at `[SP+2]`.
- Each argument occupies at least 2 bytes, because pushes are 16-bit. A `char` travels as an
  `int` (its value in the low byte, which sits at the lower address). A `long` and a `float` take 4
  bytes and a `long long`, a `double` and a `long double` 8, low word first. A struct passed by value
  is copied onto the stack, rounded up to an even size.
- The **caller** removes the arguments (`ADD SP, #n`).
- **Variadic arguments always go on the stack**, even if a later register convention passes
  named arguments in registers (the rule Apple uses on ARM64). `va_list` is a pointer into the
  caller's argument area; `va_start`, `va_arg` and `va_end` are compiler builtins exposed by
  `stdarg.h`. The compiler applies the default argument promotions (C99 §6.5.2.2p6, p7: `char` and
  `short` become `int`, and `float` becomes `double`) to a variadic argument and to every argument of
  a call through a declaration without a prototype, and requires a prototype for every variadic
  call; `va_arg(ap, double)` steps 8 bytes.
- **An old-style definition** (`int f(c, x) char c; float x; { … }`, `cc.md` § Old-style
  definitions) takes each parameter as its default argument promotion — a `char`, `short` or `_Bool`
  as an `int`, a `float` as a `double` — which is what a call through a declaration without a
  prototype pushes, and what a prototype naming the promotions (`int f(int, double);`) pushes too.
  The callee makes each its declared type on entry, in its own slot: the narrower integer is the low
  bytes already, a `_Bool` keeps the low bit, and a `float` is narrowed into the slot's low four bytes.
  At `-mint32` a `char` parameter so takes 4 bytes, not the 2 of a prototype's `char`; at
  `-mdouble=32` a `float` parameter takes 4, as a `double` does. Where an earlier prototype with as
  many parameters declares the function, the definition takes the prototype's types and each
  parameter travels as the prototype says.
- Return values:
  - `char`, `int`, pointers: in D. A `char` result is zero- or sign-extended to the full D.
  - `long` and `float`: low word in D, high word in X.
  - `double` and `long double`: as `long long`, below.
  - struct: the caller passes a hidden pointer to the result space as an extra first argument
    (pushed last); the callee fills it and returns the pointer in D.
  - `long long`: as a struct of 8 bytes — a hidden pointer to the result space as the extra first
    argument, the callee writing the eight bytes there and returning the pointer in D. Four words do
    not fit the registers that are free across a call (Y is the callee's to keep). The compiler
    reserves the space on the stack just before it pushes the arguments, so once it removes them
    the result is on the top of the stack, where it holds every 64-bit value (`cc.md` § Code
    generation).

Example — `long long g(long long a, int b)` called as `g(3, 4)`:

```
        ADD  SP, #-8    ; the result's space
        LD   D, #4
        PUSH D          ; b
        LD   D, #0
        PUSH D
        PUSH D
        PUSH D
        LD   D, #3
        PUSH D          ; a, high word first
        MOV  X, SP
        ADD  X, #10     ; the result's space, past a and b
        MOV  D, X
        PUSH D          ; the hidden pointer
        CALL g          ; D = the pointer
        ADD  SP, #12    ; the result is on the top
```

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

16-bit compares need no helper: `CMP D, [SP+o]` against a pushed operand, or `CMP D, #k` against a
constant, sets all four flags from the 16-bit difference and keeps D, so every conditional branch
works; C is the borrow (C = 1 means D < k unsigned). A 32- or 64-bit equality is `CMP D` then
`SBC D` a word at a time, Z sticky over the whole value (`bitty8.md` §6); an ordering is the same
chain with loads between, which spoil Z but no flag the ordering reads.

There is no condition for unsigned `>` or `<=` (C and Z together): the compiler compares the other
way round, `b < a` or `b >= a`, which C answers alone.

Two floating values are compared by `__cmpsf2` or `__cmpdf2`, which answer in D: −1 when a < b, 0
when a == b, 1 when a > b, 2 when they are unordered (either is a NaN). One test of that answer is
each C comparison, so a NaN makes every one false but `!=`:

| C | Test | True for |
| --- | --- | --- |
| `a == b` | `CMP B, #0` / `JZ` | 0 |
| `a != b` | `CMP B, #0` / `JNZ` | −1, 1, 2 |
| `a < b` | `CMP A, #0` / `JN` | −1 |
| `a <= b` | `CMP B, #1` / `JLT` | −1, 0 |
| `a > b` | `CMP B, #1` / `JZ` | 1 |
| `a >= b` | `CMP B, #2` / `JC` | 0, 1 |

A floating value tested against zero (`if (d)`, `!f`, `&&`, a conversion to `_Bool`) needs no helper:
its bytes ORed with the sign bit masked off are zero exactly for ±0, so a NaN is true.

## Runtime helpers

Operations the ISA lacks (multiply, divide, variable shifts, every floating operation) are calls to
`__`-prefixed helpers with a **register** convention for 16 bits, the stack convention above for
32, and for 64 bits a stack convention of their own: the left operand pushed, then the right one (a
shift's count as one word), the result written over the left operand and the right one removed by
the caller. See `runtime.md`. Helpers preserve Y like any function.

The soft-float helpers take their operands where the compiler holds them — a `float` in X:D like a
`long`, a `double` on the top of the stack like a `long long` (`cc.md` § Floating types):

| Kind | Operands | Result | The caller then drops |
| --- | --- | --- | --- |
| `float` `+ - * /` (`__addsf3` …) | a pushed (4 bytes), then b | X:D | 8 |
| `double` `+ - * /` (`__adddf3` …) | a pushed (8 bytes), then b | over a | 8 (b) |
| `__cmpsf2`, `__cmpdf2` | a pushed, then b | D: −1, 0, 1, 2 | 8 or 16 |
| to `float` or a 32-bit integer from a `float` or 32-bit integer | the operand pushed (4) | X:D | 4 |
| to `float` or a 32-bit integer from a `double` or 64-bit integer | the operand pushed (8) | X:D | 8 |
| to `double` or a 64-bit integer | an 8-byte slot, the operand in its low bytes | over the slot | nothing |

The helpers' names are libgcc's, so the convention is visible from the call: `__addsf3`, `__subsf3`,
`__mulsf3`, `__divsf3`, `__adddf3`, `__subdf3`, `__muldf3`, `__divdf3`, `__cmpsf2`, `__cmpdf2`,
`__extendsfdf2`, `__truncdfsf2`, `__float{si,unsi,di,undi}{sf,df}`, `__fix{,uns}{sf,df}{si,di}`
(`runtime.md` § Soft float). They are written for this convention, not libgcc's.

## Symbols

- C names are used unchanged in assembly and objects: `main`, `printf`. No leading underscore.
  A C name that is also a register name — `a`, `b`, `d`, `x`, `y`, `sp`, `f`, in any case — is
  written in parentheses in assembly, `CALL (f)`, `[(x)]`, so the assembler reads it as the symbol
  (`asm.md` § Operands); the symbol itself is still `f`.
- Names starting with `__` are reserved for the runtime, the linker and the C library.
- `static` functions and variables are local symbols.

## System calls

`TRAP` followed by one service byte (`bitty8.md` §7). The handler skips the service byte on
return. **Every register and flag is preserved except D**, which holds the result.

**A service with arguments takes X = the address of its argument block**, and the block is laid out
exactly as the matching C stub's arguments sit on the stack (§ Calls): one word per `int` or
pointer, four bytes for a `long`, first argument at the lowest address, every word little-endian. A
stub therefore passes the address of its own arguments, `MOV X, SP` / `ADD X, #2`, and nothing is
copied. **D answers the result, ≥ 0, or −errno** (a number from the table below). A transfer moves
at most 0x7FFF bytes, so a count is never mistaken for an error. Addresses in a block wrap past
0xFFFF, as every address does.

| Service | Name | Block at X | D |
| --- | --- | --- | --- |
| 0 | exit | `+0` status | does not return |
| 1 | abort | — (X is not read) | does not return |
| 2 | read | `+0` fd, `+2` buffer, `+4` n | bytes read, 0 at end of file |
| 3 | write | `+0` fd, `+2` buffer, `+4` n | bytes written |
| 4 | open | `+0` path, `+2` flags, `+4` mode | the new fd |
| 5 | close | `+0` fd | 0 |
| 6 | lseek | `+0` fd, `+2..+5` offset (signed 32-bit), `+6` whence | 0; the new position replaces `+2..+5` |
| 7 | isatty | `+0` fd | 1; −ENOTTY for an open fd that is not a terminal |
| 8 | unlink | `+0` path | 0 |
| 9 | rename | `+0` old path, `+2` new path | 0 |
| 10 | time | `+0..+7`, nothing read | 0; the calendar time is written into `+0..+7` |
| 11 | clock | `+0..+7`, nothing read | 0; the cycles since reset are written into `+0..+7` |

Any other service byte is not a system call: the emulator stops and reports it.

- **exit** ends the program with the whole 16-bit status (a process's exit status on the host is its
  low byte). **abort** ends it abnormally, an outcome distinct from any exit: `b8emu` says so on
  stderr and exits 134, the host's status for `SIGABRT`.
- **File descriptors** 0, 1 and 2 are open from the start onto the host's stdin, stdout and stderr; 0 is
  read-only, 1 and 2 write-only. At most **8** descriptors are open at once (0–7); `open` answers the
  lowest free one, and EMFILE when there is none. Any of the three may be closed, and its number is
  then free for `open`.
- **read** and **write** move up to n bytes; a shorter count is not an error. Reading or writing an
  fd that is not open, or not open for that direction, is EBADF; n = 0 answers 0 once the fd checks.
  A read of the console answers what one read of the host's stdin gave.
- **open** takes the address of a NUL-terminated path, the flags below, and `mode`, the permission
  bits (`mode & 0o777`) a file it creates is born with, narrowed by the host's umask. A directory is
  refused with EISDIR.
- **lseek** moves an open file's position to `offset` from the start (`SEEK_SET`), the current
  position (`SEEK_CUR`) or the end (`SEEK_END`), and writes the new position back into the block.
  A position below 0 or above 0x7FFFFFFF is EINVAL and moves nothing; any other whence is EINVAL; a
  console fd is ESPIPE. A position past the end is allowed, and a write there leaves zeroes behind.
  The block's offset is where a `long` argument sits, so its stub `_lseek` passes its own arguments
  like the others and reads the new position back from them (§ Stubs).
- **isatty** answers about the console fds as the host's own are (a pipe is not a terminal); a file
  is never one.
- **unlink** removes a name, never a directory (EISDIR); a link is removed itself, not what it names.
  **rename** moves a name, replacing what the new name held, as the host's `rename` does.
- **time** writes the calendar time, a signed 64-bit count of seconds since 1970-01-01 00:00:00 UTC
  (leap seconds not counted, as POSIX counts them), into its eight-byte block; **clock** writes the
  cycles the machine has run since reset, unsigned 64-bit, one per instruction (`bitty8.md` §5,
  Timing), the TRAP itself counted. Each block is where a `long long` result is written (§ Calls), so
  their stubs pass their hidden result pointer as X and nothing is copied (§ Stubs). Neither fails.
  `b8emu --time SECONDS` fixes the calendar time at reset, which then advances a second every
  300,000 cycles, the nominal clock; without it **time** answers the host's clock. A run paced to a
  clock (`b8emu --clock HZ`, `--realtime`) answers both exactly as an unpaced one: pacing changes
  when the cycles run, not how many have.

| Flag (open) | Value |
| --- | --- |
| `O_RDONLY`, `O_WRONLY`, `O_RDWR` | 0, 1, 2 (the access mode, bits 0–1; 3 is EINVAL) |
| `O_CREAT` | 0x0004: create the file where it is missing |
| `O_TRUNC` | 0x0008: empty it (needs write access; with `O_RDONLY` it is EINVAL) |
| `O_APPEND` | 0x0010: every write goes to the end of the file |
| `O_EXCL` | 0x0020: with `O_CREAT`, EEXIST where anything is there, a link included (alone, EINVAL) |

Any other bit is EINVAL. `SEEK_SET`, `SEEK_CUR` and `SEEK_END` are 0, 1 and 2.

| errno | Value | errno | Value |
| --- | --- | --- | --- |
| `EPERM` | 1 | `ENOENT` | 2 |
| `ESRCH` | 3 | `EINTR` | 4 |
| `EIO` | 5 | `ENXIO` | 6 |
| `E2BIG` | 7 | `ENOEXEC` | 8 |
| `EBADF` | 9 | `ECHILD` | 10 |
| `EAGAIN` | 11 | `EWOULDBLOCK` | 11 |
| `ENOMEM` | 12 | `EACCES` | 13 |
| `EFAULT` | 14 | `EBUSY` | 16 |
| `EEXIST` | 17 | `EXDEV` | 18 |
| `ENODEV` | 19 | `ENOTDIR` | 20 |
| `EISDIR` | 21 | `EINVAL` | 22 |
| `ENFILE` | 23 | `EMFILE` | 24 |
| `ENOTTY` | 25 | `ETXTBSY` | 26 |
| `EFBIG` | 27 | `ENOSPC` | 28 |
| `ESPIPE` | 29 | `EROFS` | 30 |
| `EMLINK` | 31 | `EPIPE` | 32 |
| `EDOM` | 33 | `ERANGE` | 34 |
| `EDEADLK` | 35 | `ENAMETOOLONG` | 36 |
| `ENOLCK` | 37 | `ENOSYS` | 38 |
| `ENOTEMPTY` | 39 | `ELOOP` | 40 |
| `ENOMSG` | 42 | `EIDRM` | 43 |
| `ENOLINK` | 67 | `EPROTO` | 71 |
| `EMULTIHOP` | 72 | `EBADMSG` | 74 |
| `EOVERFLOW` | 75 | `EILSEQ` | 84 |
| `ENOTSOCK` | 88 | `EDESTADDRREQ` | 89 |
| `EMSGSIZE` | 90 | `EPROTOTYPE` | 91 |
| `ENOPROTOOPT` | 92 | `EPROTONOSUPPORT` | 93 |
| `ESOCKTNOSUPPORT` | 94 | `EOPNOTSUPP` | 95 |
| `ENOTSUP` | 95 | `EAFNOSUPPORT` | 97 |
| `EADDRINUSE` | 98 | `EADDRNOTAVAIL` | 99 |
| `ENETDOWN` | 100 | `ENETUNREACH` | 101 |
| `ENETRESET` | 102 | `ECONNABORTED` | 103 |
| `ECONNRESET` | 104 | `ENOBUFS` | 105 |
| `EISCONN` | 106 | `ENOTCONN` | 107 |
| `ETIMEDOUT` | 110 | `ECONNREFUSED` | 111 |
| `EHOSTUNREACH` | 113 | `EALREADY` | 114 |
| `EINPROGRESS` | 115 | `ESTALE` | 116 |
| `EDQUOT` | 122 | `ECANCELED` | 125 |
| `EOWNERDEAD` | 130 | `ENOTRECOVERABLE` | 131 |

The table is every name POSIX.1-2024's `<errno.h>` defines, with Linux's numbers (the traditional
Unix ones, Version 7's, 1 to 34, agree). EWOULDBLOCK is EAGAIN's number and ENOTSUP EOPNOTSUPP's, as
POSIX allows and Linux has them. The STREAMS names POSIX.1-2024 dropped (ENODATA, ENOSR, ENOSTR,
ETIME) and Linux's EDEADLOCK are not defined. The services answer only the few they need (below);
the rest are for the C library's and a port's own use. A host failure none of them names is EIO. EDOM, ERANGE and
EILSEQ are the C library's alone, the three C99 §7.5 requires (ERANGE: `strtol` and `strtoul` out
of range; nothing in the library answers EDOM or EILSEQ, which name a math function's domain and a
multibyte character); no service answers them. EOVERFLOW (`getdelim` past `SSIZE_MAX`) and
EAFNOSUPPORT (`inet_pton` and `inet_ntop` of an unknown family) are the C library's too, POSIX's
(`libc.md` § POSIX input and output, § Internet addresses). ENOSYS is for a target's stubs, answering a service the target does not
have (a board with no files); the emulator serves every service.

### The sandbox

A program reaches host files only beneath one directory, `b8emu --root <dir>` (the `emu` library's
`set_root`). Without one, `open`, `unlink` and `rename` answer EACCES. A path is refused with:

| Path | errno |
| --- | --- |
| no NUL within its first 128 bytes (a path is at most 127 bytes) | ENAMETOOLONG |
| empty | ENOENT |
| not UTF-8 | EINVAL |
| absolute (starting with `/`) | EACCES |
| a `..` that climbs above the root, counted on the path's own components | EACCES |
| leading through a symbolic link, at any component, to a real location outside the root | EACCES |
| ending in a link to nothing (where it would lead cannot be checked); `O_CREAT \| O_EXCL` answers EEXIST | EACCES |
| the root itself, for `unlink` and `rename` | EACCES |

`.` and empty components are dropped and `..` takes away the component before it, then the
directory the path names is resolved on the host, links and all, and must still lie beneath the
root; `open` resolves the last component too, since it opens what a link names, while `unlink`,
`rename` and an `O_CREAT | O_EXCL` open act on the name itself. A link that stays beneath the root is followed. The program has no
service that makes a link or a directory, so the paths it is checked against are the host's own.

The emulator serves these itself in hosted mode (no TRAP handler needed in the program). On
hardware, a TRAP handler at the vector implements them over memory-mapped devices.

### Stubs

C reaches the services through **system stubs**, as newlib reaches its libgloss: portable C over a
small set of functions a target supplies. `libb8host.b8a` (sources `sys/hosted/`) is the set for
the emulator, each stub a TRAP; a board supplies its own.

| Stub | Service |
| --- | --- |
| `int _read(int fd, void *buf, unsigned n)` | 2 |
| `int _write(int fd, const void *buf, unsigned n)` | 3 |
| `int _open(const char *path, int flags, int mode)` | 4 |
| `int _close(int fd)` | 5 |
| `long _lseek(int fd, long offset, int whence)` | 6 |
| `int _isatty(int fd)` | 7 |
| `int _unlink(const char *path)` | 8 |
| `int _rename(const char *old, const char *new)` | 9 |
| `long long _time(void)` | 10 |
| `unsigned long long _clock(void)` | 11 |
| `void _exit(int status)` | 0 |
| `void _abort(void)` | 1 |
| `void *_sbrk(int incr)` | none |

A stub answers what the service did; on a negative D it stores −D in `int __b8_errno` and answers
−1, except `_isatty`, which answers 0 then (C's `isatty`). `_lseek` answers the position the service
wrote back into its offset argument, low word in D and high in X as a `long` is returned, or −1L.
`_time` and `_clock` hand the service their hidden result pointer (`[SP+2]`) as X, so the service
writes the result where the caller wants it, and answer the pointer in D; they cannot fail here, and
a target without the service answers all ones (−1LL) with ENOSYS. `_exit` and `_abort` do not return.
C declares the stubs in `sys/b8stubs.h` and reads `__b8_errno` as `errno.h`'s `errno` (`libc.md`
§ Errors); the C library calls nothing else of the target's.

`_sbrk` is memory, not a service: the break starts at the linker's `__heap_start` (the end of
`.bss`) and moves by `incr` bytes, answering the old break. It refuses, answering `(void *)-1`
with ENOMEM and moving nothing, a break that would pass 0xFFFF, fall below `__heap_start`, or come
within **256 bytes** of SP at the call (the stack's room to grow below the frame that asked); a
sysroot's `sbrk_margin` sets that number (`libc.md` § Configuration). It assumes the heap lies below
the stack, as the default map places them.

**The stubs take and answer words whatever `int` is.** The table is the default's spelling;
`sys/b8stubs.h` declares them with `__b8_word` and `__b8_uword`, which are `int` and `unsigned int`
with a 16-bit `int` and `short` and `unsigned short` with a 32-bit one, so the same assembly serves
both libraries. `_exit` alone takes an `int` at either width, as POSIX's `unistd.h` declares it: a
32-bit `int` travels low word first (§ The 32-bit int), so the stub reads the status's low 16 bits at
`[SP+2]` either way. Beside a 32-bit-`int` library, `__b8_errno` is four bytes and a failure stores the
error number with its high word cleared (`sys/hosted/int32/`'s `__b8_errno.s` and `_sbrk.s`, the
two members of that `libb8host.b8a` that differ).

### The none host

`b8cc --make-sysroot DIR --host none` builds a sysroot for a machine with no system at all: its
`libb8host.b8a` is `sys/none/`, with the same members under the same names, and holds no TRAP.

| Stub | What it does |
| --- | --- |
| `_read`, `_write`, `_open`, `_close`, `_unlink`, `_rename` | answer −1 with `__b8_errno` = ENOSYS (38) |
| `_lseek` | answers −1L (D and X both −1) with ENOSYS |
| `_time`, `_clock` | write −1LL (eight bytes of 0xFF) into the result and answer its pointer, with ENOSYS: C99's "not available", so `time` and `clock` answer −1 |
| `_isatty` | answers 0 with ENOSYS, so `stdout` is fully buffered |
| `_exit` | `DI`, then `HLT` for ever: the status stays where the caller pushed it, at `[SP+2]`, for a debugger |
| `_abort` | the same at its own address, so the two are told apart by PC |
| `_sbrk` | the break moves within a fixed heap, from `__heap_start` to the sysroot's `heap_top` (0xF000 by default): growing past `heap_top` or 0xFFFF, or shrinking below `__heap_start`, answers `(void *)-1` with ENOMEM and moves nothing |

`_exit` halts rather than calling service 0, which a machine with no system does not have; in the
emulator the run ends `halted` (`b8emu: halted at PC …`, `debugger.md`'s `halted: HLT with
interrupts off`). So `malloc` works on bare metal, while `fopen` fails with `errno == ENOSYS` and
`printf` to `stdout` fails cleanly: it buffers, and the flush answers EOF with `stdout`'s error
indicator set and ENOSYS. The stack is the program's to keep above `heap_top`. `__b8_errno` and the
`__b8_result` tail are `sys/hosted/`'s (two bytes, or four beside a 32-bit `int`), which hold no
TRAP; every failing stub reaches it with −errno in D, so one source serves both widths.

**A target's own stubs.** A board that has some of the services links its own archive in
`libb8host.b8a`'s place (`b8cc -nostdlib crt0.b8o … libc.b8a libboard.b8a libb8rt.b8a`, or a
sysroot directory whose `libb8host.b8a` is replaced). It defines every stub of the table above with
the convention of § Calls: arguments pushed right to left, each a word (`__b8_word`, `__b8_uword`)
or a `long` or pointer as declared in `sys/b8stubs.h`, the caller removing them; the answer in D,
in X:D for `_lseek`, and for `_time` and `_clock` eight bytes written through the hidden pointer,
which D answers; A, B, X and F free to clobber, Y and SP preserved. A failure answers −1
(0 for `_isatty`) with the error number in `__b8_errno`, which is two bytes beside a 16-bit `int`
library and four beside a 32-bit one (high word 0); ENOSYS is the number for a service the target
lacks. `_exit` and `_abort` never return. `_sbrk` answers the old break and keeps the heap where the
target's memory has room. The archive also defines `__b8_errno` itself (copying `sys/hosted/`'s
`__b8_errno.s` is the simplest). A program may instead define any one stub, which is then not pulled
from the archive.

## The 32-bit int

`b8cc -mint32` compiles for a second ABI, the default's in every respect but these:

| C type | Size (bytes) | Notes |
| --- | --- | --- |
| `int`, `unsigned int`, an enumeration | 4 | as `long` is: little-endian, low word first |
| `short`, `long`, `long long`, pointers | 2, 4, 8, 2 | unchanged |
| `size_t` / `ptrdiff_t` | 2 | `unsigned short` / `short`, still a pointer wide (as GCC's H8/300 port has them with `-mint32` and 16-bit pointers) |
| `wchar_t` | 2 | `unsigned short`, still 16 bits, so a wide string is the same bytes; it now promotes to `int` |
| `wint_t` | 4 | `unsigned int`, which an `unsigned short` could not be: it would promote |

- **Conversions.** Every type narrower than `int`, `unsigned short` and `size_t` among them, promotes
  to `int`. `int` and `long` have one width, so `unsigned int` meeting `long` is `unsigned long`
  (C99 §6.3.1.8). `int` arithmetic wraps at 32 bits.
- **Calls.** An `int` argument takes 4 bytes, low word first, as a `long` does; a `char` or `short`
  travels as such an `int` (its value in the low bytes), so `va_arg(ap, int)` steps 4 bytes and
  `va_arg` of a pointer 2. Named parameters of type `char` or `short` still take 2 (4 in an
  old-style definition, which takes them as `int`s). An `int` is
  returned in X:D, high word in X, as a `long` is; `char`, `short` and pointers in D.
- **Conditions** test all 32 bits; `!`, `&&`, `||` and the comparisons answer an `int` 0 or 1 in X:D.
- **Bit-fields** of `int` and `unsigned int` are up to 32 bits wide; one of 31 bits or fewer promotes
  to `int`, an `unsigned : 32` to `unsigned int`.
- **The library** is built for it as a whole (`b8cc --make-sysroot <dir> -mint32`): its C members
  compiled so, `setjmp` and `longjmp` from `libc/arch/bitty8/src/int32/` (they answer in X:D, and a `jmp_buf` of
  three `int`s is 12 bytes, the fourth word `longjmp`'s scratch), and `libb8host.b8a`'s `errno` four
  bytes wide. `libb8rt.b8a` and `crt0.b8o` are the same: the helpers work on words and `long`s.
- **Mixing is refused one way.** Every unit compiled with `-mint32` imports `__b8_abi_int32`,
  defined only by the 32-bit library's member `__b8_int32.s`, so such a unit linked with a 16-bit
  library is an undefined-symbol error naming it. A 16-bit unit carries no mark (its objects are
  what they always were), so one linked with a 32-bit library is not caught: do not mix them.

## The 32-bit double

`b8cc -mdouble=32` compiles for a third ABI, as avr-gcc and clang give `-mdouble=32` for avr, the
default's (or `-mint32`'s, with which it composes) in every respect but these:

| C type | Size (bytes) | Notes |
| --- | --- | --- |
| `double`, `long double` | 4 | IEEE 754 binary32, as `float`: little-endian, low word first; still types of their own |

- **Calls.** A `double` or `long double` argument takes 4 bytes, as a `float` does, and is returned in
  X:D, high word in X — no hidden pointer. A `float` passed where no prototype says, or among a
  variadic call's arguments, is promoted to `double`, so it travels as itself, and `va_arg(ap, double)`
  and `va_arg(ap, long double)` step 4 bytes.
- **Arithmetic** in `double` is binary32's: every operation, comparison and conversion calls the `sf*`
  helpers (`__addsf3`, `__cmpsf2`, `__fixsfdi`, …), and a conversion between two of the floating types
  is no code at all. No `df*` member of the runtime, `sfdf` among them, is linked.
- **The predefined macros and `<float.h>`**: `__SIZEOF_DOUBLE__` and `__SIZEOF_LONG_DOUBLE__` are 4,
  `DBL_*` and `LDBL_*` are `FLT_*`'s; `FLT_EVAL_METHOD` stays 0.
- **The library** is built for it as a whole (`b8cc --make-sysroot <dir> -mdouble=32`, `libc.md`
  § The 32-bit double): each double and long double function is its float one under a second name,
  printf and strtod read and write binary32. `libb8rt.b8a`, `libb8host.b8a` and `crt0.b8o` are the
  same.
- **Mixing is refused one way**, as for `int`: every unit compiled with `-mdouble=32` imports
  `__b8_abi_double32`, defined only by the library's member `__b8_double32.s`; and the sysroot's
  `b8config.h` stops a unit compiled for the other `double` with `#error`.

## Interrupt handlers

IRQ entry saves only PC and F, and so does NMI's (`bitty8.md` §7). A handler written in C is marked
`__interrupt`; the compiler then saves and restores every register it uses (A, B, X, Y) and returns
with `RETI`, which serves either. Its vector is the one crt0 installs, `__nmi` or `__irq`, which a program overrides by defining
the name (`runtime.md` § Start-up).
