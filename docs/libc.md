# Bitty8 C library

A small freestanding-plus C library: enough for the test corpus, small programs and games. It
follows `abi.md`. Three archives ship:

| Archive | Contents | Written in |
| --- | --- | --- |
| `libb8rt.b8a` | `crt0` and the compiler's helpers (`runtime.md`) | assembly |
| `libc.b8a` | the headers' functions below | C, with assembly where noted |
| `libb8host.b8a` | the emulator's system stubs (`abi.md` § Stubs) | assembly |

Every function is its own archive member, so unused functions cost nothing.

`libc.b8a` is portable C, as newlib is: it reaches the system only through the stubs `sys/b8stubs.h`
declares, and no member of it holds a TRAP (the test `libc_archive_holds_no_trap` decodes every one).
A target supplies the stubs: `libb8host.b8a`, from `sys/hosted/`, is the emulator's set, and a board
brings its own `sys/<board>/`. A hosted program links

```
b8ld -o prog.bin crt0.b8o prog.b8o libc.b8a libb8host.b8a libb8rt.b8a
```

in that order, because each archive is searched once (`object-format.md` § Linking): the C library
calls the stubs, and both call the runtime's helpers, while `crt0`, an object, is loaded first and
so its call of `exit` is already waiting when `libc.b8a` is searched.

## Startup (`crt0`, in `libb8rt`)

1. `LD SP, #__stack_top`.
2. Zero `.bss` (`__bss_start` to `__bss_end`).
3. Copy `.data` from `__data_load` to `__data_start` (`__data_size` bytes; nothing when loaded in
   place).
4. `CALL main` (no `argc`/`argv`).
5. Pass `main`'s result to `exit`.

`crt0` also supplies the `.vectors` section: RESET → `_start`, TRAP → `__trap` and IRQ → `__irq`,
whose defaults in `libb8rt` halt. A program overrides either by defining it. Nothing refers to
`_start`, so a link names `crt0.b8o` first as an object (`runtime.md` § Start-up).

## Headers and scope

| Header | Provides |
| --- | --- |
| `stddef.h` | `size_t`, `ptrdiff_t`, `NULL`, `offsetof` |
| `stdint.h` | `int8_t` … `uint32_t`, `intptr_t`, limits |
| `stdbool.h` | `bool`, `true`, `false` |
| `limits.h` | `CHAR_BIT`, `INT_MAX`, `LONG_MAX`, … |
| `stdarg.h` | `va_list` (a `char *`), `va_start`, `va_arg`, `va_end`, `va_copy` |
| `string.h` | `memcpy`, `memmove`, `memset`, `memcmp`, `strlen`, `strcpy`, `strncpy`, `strcat`, `strcmp`, `strncmp`, `strchr`, `strrchr`, `strstr` |
| `ctype.h` | `isalpha`, `isdigit`, `isalnum`, `isspace`, `isupper`, `islower`, `isxdigit`, `ispunct`, `toupper`, `tolower` |
| `stdlib.h` | `abs`, `labs`, `atoi`, `atol`, `strtol`, `strtoul`, `rand`, `srand`, `malloc`, `free`, `calloc`, `realloc`, `qsort`, `bsearch`, `exit`, `abort` |
| `stdio.h` | `putchar`, `getchar`, `puts`, `printf`, `sprintf`, `snprintf`, `vprintf`, `vsprintf`, `vsnprintf` |
| `errno.h` | `errno`, and the `E` numbers of `abi.md` § System calls |
| `sys/b8stubs.h` | the system stubs of `abi.md` § Stubs and `_open`'s `O_` flags (Bitty8's own header) |
| `setjmp.h` | `jmp_buf`, `setjmp`, `longjmp` (assembly: saves SP, Y and the return address) |
| `assert.h` | `assert` (prints file and line, then `abort`) |

`long` support arrives with the compiler's 32-bit step, and `float` (with `%f` taking a
`float`) after that. Until then `stdint.h` has no 32-bit types and `limits.h` no `LONG_` limits.
`int16_t` and `uint16_t` are `int` and `unsigned int` (clang's msp430 headers make them `short`;
the widths are the same). `offsetof` is the compiler's `__builtin_offsetof` (`cc.md` § The type
checker), so it is an integer constant expression, as C99 §7.17 asks.

`string.h`, `ctype.h` and `stdlib.h` are written in C, one function to a file under `libc/src/`, and
compiled by `cc`. `string.h` compares bytes as `unsigned char`; `strchr` and `strrchr` look for `(char)c`,
the terminating NUL included. `ctype.h` is the "C" locale, which is ASCII: an argument is `EOF` or an
`unsigned char` value, every byte from 128 up is in no class, and `toupper` and `tolower` leave
anything but a letter, `EOF` included, unchanged.

`stdlib.h` has `NULL`, `size_t`, `EXIT_SUCCESS` (0), `EXIT_FAILURE` (1), `RAND_MAX` (32767)
and `abs`, `atoi`, `rand`, `srand`, `malloc`, `free`, `calloc`, `realloc` (§ Memory allocation),
`qsort`, `bsearch`, `exit` and `abort`. `atoi` skips `isspace` bytes,
takes one `+` or `-`, and reads decimal digits up to the first byte that is not one; no digits give
0, and a value outside `int` is undefined (C99 §7.20.1). `qsort` is a heapsort — O(n log n)
comparisons on any input, no recursion, no memory beyond its frame — so equal elements may end in
any order; `bsearch` passes the key as the first argument of every comparison (C99 §7.20.5.1).
Not in it: `labs`, `atol`, `strtol` and `strtoul`, which take or answer a `long`, wait for the
compiler's `long`.

The tests build `libc.b8a` from every source, link each test program as `crt0.b8o prog.b8o libc.b8a
libb8host.b8a libb8rt.b8a`, and hold it to the same program built by host clang over the host's C
library. Not provided: `double`, `long long`, files and streams beyond the console, `scanf`, locales,
wide characters, time, signals.

## Errors

`errno.h`'s `errno` is `__b8_errno`, the word a failing stub stores its error number in (`abi.md`
§ Stubs), so it is a modifiable `int` lvalue, as C99 §7.5 asks, and a stub that succeeds leaves it
alone. Its `E` macros are exactly the table of `abi.md` § System calls, Bitty8's own numbers: a
host's differ (macOS's `ENOTEMPTY` is 66), so the test holds `errno.h` to that table, read from the
document itself, not to host clang.

`sys/b8stubs.h` declares the stubs and `_open`'s `O_` flags. It is Bitty8's own header rather than
a `unistd.h`, because the stubs are not POSIX's functions: they take the underscore names a target
supplies, `_isatty` answers 0 on failure, and `_sbrk` is the allocator's.

## I/O

`putchar`, `getchar`, `exit` and `abort` are C over the stubs. `putchar` writes the byte
`(unsigned char)c` to fd 1 with `_write` and answers it (C99 §7.19.7.3), so `putchar(-1)` is 255;
when the write fails — fd 1 closed — it answers `EOF`, with `errno` set. `getchar` reads one byte of
fd 0 with `_read` and answers it as an `unsigned char`, so a byte from 0x80 up is never `EOF`; at the
end of the input, and when the read fails, it answers `EOF`. `exit` hands its status to `_exit`,
whose whole word is the emulator's outcome (`abi.md` § System calls); every byte written has already
reached fd 1, so it has nothing to flush, and an `atexit` handler, which this library does not
have, would run in it before `_exit`. `abort` calls `_abort`, which ends the program abnormally:
`b8emu` exits 134.

`puts` and `printf` write in chunks, so output is one `_write` per chunk rather than one per
character: `__write(buf, n)`, which writes to fd 1 and writes again after a short count, is the
family's one way out. `puts` is two writes, the string and the newline, and answers 0, or `EOF` when
a write fails. `printf` and `vprintf` gather their output in a 32-byte buffer on their own frame and
write it each time it fills and once at the end, so their output and `putchar`'s interleave in
program order. Every function of the family answers the number of bytes it produced (for `snprintf`
and `vsnprintf`, the number it would have produced with room enough), whether or not the console
took them: `printf` and `vprintf` do not see a failed write.

`stdio.h` declares the `v` forms over `__b8_va_list`, a `char *` like `stdarg.h`'s `va_list`,
because C99 §7.19.1 forbids `stdio.h` to define `va_list` itself. The family is written in C under
`libc/src/` — one function to a file, all over one formatting core, `__format.c`, which writes into a
*sink* (`__stdio.h`): a buffer and the room left in it, and for the console the buffer to flush.

### `printf` subset

- **Conversions** `%d %i %u %x %X %o %c %s %p %%`. `%p` is `0x` and exactly four lowercase hex
  digits (`0x00a0`); `%c` writes the low byte of its `int`, a NUL included.
- **Flags** `-`, `+`, space, `#` and `0`, in any order and repeated. `+` and space give a sign to `%d`
  and `%i` only, `+` winning over space. `#` puts `0x` (`0X`) before a nonzero `%x` (`%X`) and makes
  the first digit of `%o` a 0, which `%#.0o` of 0 prints as `0`. `-` beats `0`, and a precision turns
  `0` off for an integer conversion (C99 §7.19.6.1p6).
- **Field width** and **precision**, either of them `*`: a negative `*` width is the `-` flag and its
  magnitude, a negative `*` precision is no precision. The precision is the minimum number of digits
  of an integer conversion — precision 0 prints nothing for the value 0, padding and all — and the
  maximum number of bytes of `%s`, which then reads no further, so an array with no NUL is fine.
- **Length modifiers** `hh` (the argument converted to `signed char` or `unsigned char`) and `h`
  (to `short`, which `int` already is).
- **A null `%s`** is undefined in C; this library writes `(null)`, cut by a precision like any other
  string.
- **Deliberately absent**: `l` and `ll`, which wait for the compiler's `long` (`cc.md` § What is
  refused), and with them `%f` and the other floating conversions, which wait for `float`; `L`, `j`, `z`
  and `t`; `%n`. A `%` sequence outside the set — an absent modifier or conversion, or a `%` that ends
  the format — is written as it stands, takes no argument, and is counted like any other output.

`snprintf(s, n, …)` and `vsnprintf` follow C99 §7.19.6.5: at most n − 1 bytes are stored, then a
NUL; with n = 0 nothing is stored and `s` may be null, so `snprintf(NULL, 0, …)` measures. `sprintf`
and `vsprintf` take the rest of the address space as their room. The tests hold every conversion,
flag, width, precision and modifier to the same program built by host clang over the host's C
library, with 16-bit values so a 32-bit host `int` prints what Bitty8's does; `%p`, a null `%s` and
the sequences written as they stand, where the host differs or has no answer, are held to the text
above.

## Pseudo-random numbers

`rand` is a linear congruential generator over 16 bits of state:

```
next = next * 25173 + 13849   (mod 65536)
rand() = next >> 1            (0 … RAND_MAX)
```

The constants satisfy Hull–Dobell (13849 is odd, 25173 − 1 is a multiple of 4), so the state runs
through all 65536 values before it repeats. `rand` answers the top 15 bits, the better ones of a
power-of-two modulus. `srand(seed)` sets `next` to `seed`, and before any `srand` the state is 1, as
if `srand(1)` had been called (C99 §7.20.2.2). The sequence is fixed: the tests hold it to a host
program computing the same formula, since the host's `rand` is a different generator. The C
standard's example generator needs a 32-bit `long` of state, which the compiler does not yet have.

## Memory allocation

`malloc`, `free`, `calloc` and `realloc` (C99 §7.20.3) are C over the `_sbrk` stub, four members
sharing the internal `__heap.h`. The heap is one run of blocks from where the break stood at the first
`malloc` up to the break, which `_sbrk` keeps 256 bytes below the stack (`abi.md` § Stubs).

**Blocks.** Each block is a 2-byte header and its payload. The header is the block's whole size,
itself included, and that size is always even, so bit 0 marks the block in use. A request of n bytes
takes a block of n + 2 rounded up to even: `malloc(10)` takes 12 bytes. The first `malloc` moves an
odd break up one byte, so every header and every result is even — stricter than the ABI's alignment
of 1; it costs at most a byte per block and buys the in-use bit, so a header is one word. There is no
footer and no separate free list: the blocks are the list, walked from the first by each header's
size. On a 64 KB machine a heap holds tens of blocks, not thousands, and the walk is cheaper in code
than the links, which a free block of 2 bytes would have no room for.

**`malloc`** walks the heap and takes the first free block big enough (first fit), cutting it to
the size asked for when anything is left over; a leftover of 2 bytes is a free block with no payload.
Before it tests a free block it merges into it every free block that follows, so adjacent free
blocks always serve as one, whichever order they were freed in. When no block fits it moves the break
by exactly the shortfall — the whole block, or, when the last block is free, what that block lacks —
and gives nothing back to `_sbrk`; `_sbrk` is a few instructions over memory, not a system call, so
growing in chunks would buy nothing and strand the chunk's tail. `_sbrk` takes an `int`, so a move of
more than 0x7FFF bytes is two calls, the first undone if the second is refused. A refused move answers
NULL with `_sbrk`'s ENOMEM, the break where it was; a request over 0xFFFC bytes, whose block would
pass 0xFFFF, answers NULL with ENOMEM without asking.

**`free`** clears the block's in-use bit; `free(NULL)` does nothing. Merging is left to the next walk,
which gives the same blocks merging in `free` would and keeps `free` to a few instructions.

**`calloc(nmemb, size)`** answers NULL with ENOMEM when nmemb × size passes 0xFFFF — with a 16-bit
`size_t` that is easy, and 256 × 256 would wrap to 0 — and otherwise `malloc`s the product and zeroes
it.

**`realloc(p, n)`**: `realloc(NULL, n)` is `malloc(n)`. Otherwise it merges every free block after p's
into it; if that is enough it cuts the block to the new size in place, the rest a free block — so a
shrink never moves, and neither does a grow over free neighbours. If not, it `malloc`s n bytes,
copies the old payload, and frees the old block, the merged space with it. A failure answers NULL with
ENOMEM and leaves p valid, its contents and its place as they were.

**Size 0** takes C99 §7.20.3's second choice — as if the size were some nonzero value — in both
functions: `malloc(0)` answers a block with no payload, a header alone, a non-null pointer of its own;
`realloc(p, 0)` cuts p's block to that and answers p, the rest freed. Either is freed like any other.

The allocator takes itself to be the break's only mover: a program that moves the break with `_sbrk`
itself must not also use `malloc`. The tests hold what is portable — contents kept across `realloc`,
results even and disjoint, `calloc` zeroing, a 2000-operation fixed-seed stress run's counts and
checksum — to host clang, and where each block lands, how far the break moves, exhaustion and
`calloc`'s overflow to this section.

## Size budget

Target sizes: `crt0` under 64 bytes, `string.h` complete under 1 KB, `printf` under 1.5 KB, the
allocator under 1 KB.

Measured, as bytes of `.text` with no peephole pass (the test `lib_function_sizes_and_the_budgets`
holds `string.h` under its 1 KB, `printf` — `printf`, `vprintf` and `__format`, the C a program
calling `printf` links — under its 1.5 KB, and the allocator — `malloc`, `free`, `calloc` and
`realloc` — under its 1 KB):

| `string.h` | bytes | `ctype.h` | bytes | `stdlib.h` | bytes | `stdio.h` | bytes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `memcpy` | 61 | `isalpha` | 43 | `abs` | 21 | `__format` | 1404 |
| `memmove` | 137 | `isdigit` | 27 | `atoi` | 163 | `printf` | 31 |
| `memset` | 47 | `isalnum` | 59 | `rand` | 24 | `vprintf` | 93 |
| `memcmp` | 93 | `isspace` | 35 | `srand` | 6 | `sprintf` | 35 |
| `strlen` | 43 | `isupper` | 27 | `qsort` | 423 | `vsprintf` | 66 |
| `strcpy` | 47 | `islower` | 27 | `bsearch` | 116 | `snprintf` | 38 |
| `strncpy` | 102 | `isxdigit` | 59 | `exit` | 8 | `vsnprintf` | 76 |
| `strcat` | 67 | `ispunct` | 75 | `abort` | 4 | `puts` | 46 |
| `strcmp` | 81 | `toupper` | 29 | `malloc` | 538 | `putchar` | 48 |
| `strncmp` | 101 | `tolower` | 29 | `free` | 29 | `getchar` | 43 |
| `strchr` | 57 | | | `calloc` | 91 | `__write` | 74 |
| `strrchr` | 61 | | | `realloc` | 146 | | |
| `strstr` | 100 | | | | | | |
| **total** | **997** | **total** | **410** | **total** | **1569** | **total** | **1954** |

The stubs these call are `libb8host.b8a`'s, not counted here (`rt_host_library_member_sizes`):
`_write` and `_read` are 9 bytes each, sharing `__b8_errno`'s 14-byte tail, `_exit` 6 and
`_abort` 2.

`printf` comes to 1528 bytes of its 1536, plus `__write` and the `_write` stub. To fit, `__format` keeps the sink
and the `va_list` of the call in progress in two static words rather than passing them to each helper
— so it is not reentrant, which nothing needs, since nothing it calls formats again — and reads every
argument as one word through a single helper.

`atoi` calls `isspace` and `isdigit`, and `rand`, `atoi`, `qsort` and `bsearch` call the runtime's multiply,
so a program using them links those members too; `srand` links `rand`'s, which holds the state.

The allocator comes to 804 bytes of its 1024, plus the 64-byte `_sbrk` stub. `malloc`'s 538 hold the
heap walk, the merge and the cut that `realloc` shares, and the two-step move of the break; `calloc`
calls the runtime's divide for its overflow test and `memset`, and `realloc` calls `memcpy`.
