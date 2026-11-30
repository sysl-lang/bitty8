# Bitty8 C library

A small freestanding-plus C library: enough for the test corpus, small programs and games. It
follows `abi.md`. Two archives ship:

| Archive | Contents | Written in |
| --- | --- | --- |
| `libb8rt.b8a` | `crt0` and the compiler's helpers (`runtime.md`) | assembly |
| `libc.b8a` | the headers' functions below | C, with assembly where noted |

Every function is its own archive member, so unused functions cost nothing.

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
| `stdarg.h` | `va_list` (a `char *`), `va_start`, `va_arg`, `va_end` |
| `string.h` | `memcpy`, `memmove`, `memset`, `memcmp`, `strlen`, `strcpy`, `strncpy`, `strcat`, `strcmp`, `strncmp`, `strchr`, `strrchr`, `strstr` |
| `ctype.h` | `isalpha`, `isdigit`, `isalnum`, `isspace`, `isupper`, `islower`, `isxdigit`, `ispunct`, `toupper`, `tolower` |
| `stdlib.h` | `abs`, `labs`, `atoi`, `atol`, `strtol`, `strtoul`, `rand`, `srand`, `malloc`, `free`, `calloc`, `realloc`, `qsort`, `bsearch`, `exit`, `abort` |
| `stdio.h` | `putchar`, `getchar`, `puts`, `printf`, `sprintf`, `snprintf`, `vprintf`, `vsnprintf` |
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

`stdlib.h` so far has `NULL`, `size_t`, `EXIT_SUCCESS` (0), `EXIT_FAILURE` (1), `RAND_MAX` (32767)
and `abs`, `atoi`, `rand`, `srand`, `qsort`, `bsearch` and `exit`. `atoi` skips `isspace` bytes,
takes one `+` or `-`, and reads decimal digits up to the first byte that is not one; no digits give
0, and a value outside `int` is undefined (C99 §7.20.1). `qsort` is a heapsort — O(n log n)
comparisons on any input, no recursion, no memory beyond its frame — so equal elements may end in
any order; `bsearch` passes the key as the first argument of every comparison (C99 §7.20.5.1).
Not yet in it: `labs`, `atol`, `strtol` and `strtoul`, which take or answer a `long`, wait for the
compiler's `long`; `malloc`, `free`, `calloc` and `realloc` are their own piece of work (§ Memory
allocation); `abort` waits on its exit status, which § System calls of `abi.md` does not yet give.

The tests build `libc.b8a` from every source,
link each test program as `crt0.b8o prog.b8o libc.b8a libb8rt.b8a`, and hold it to the same program
built by host clang over the host's C library. Not provided: `double`, `long long`, files and streams beyond the console, `scanf`,
locales, wide characters, time, signals, `errno` beyond what `strtol` needs.

## I/O

`putchar`, `getchar` and `exit` are assembly stubs over the TRAP services in `abi.md`:

```
putchar:  LD   D, [SP+2]     ; int putchar(int c)
          TRAP
          .byte 1            ; prints B; registers preserved
          CLR  A             ; D = (unsigned char)c
          RET
```

`putchar` answers the byte it wrote, `(unsigned char)c` (C99 §7.19.7.3), so `putchar(-1)` is 255,
never `EOF`.

`puts` and `printf` write through service 3 (`write`) in chunks, so output is one trap per
chunk rather than one per character.

### `printf` subset

Conversions `%d %i %u %x %X %o %c %s %p %%`, the `l` length modifier for `long`, and flags `-`,
`0`, field width, and precision for `%s`. A `%` sequence outside this set is printed as-is.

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

`malloc` is a first-fit free list with a 2-byte size header per block, between `__heap_start`
and a guard 256 bytes below the current SP. `free` merges adjacent free blocks.

## Size budget

Target sizes: `crt0` under 64 bytes, `string.h` complete under 1 KB, `printf` under 1.5 KB.

Measured, as bytes of `.text` with no peephole pass (the test `lib_function_sizes_and_the_string_h_budget`
holds `string.h` under its budget):

| `string.h` | bytes | `ctype.h` | bytes | `stdlib.h` | bytes |
| --- | --- | --- | --- | --- | --- |
| `memcpy` | 61 | `isalpha` | 43 | `abs` | 19 |
| `memmove` | 137 | `isdigit` | 27 | `atoi` | 163 |
| `memset` | 47 | `isalnum` | 59 | `rand` | 24 |
| `memcmp` | 93 | `isspace` | 35 | `srand` | 6 |
| `strlen` | 43 | `isupper` | 27 | `qsort` | 419 |
| `strcpy` | 47 | `islower` | 27 | `bsearch` | 112 |
| `strncpy` | 102 | `isxdigit` | 59 | | |
| `strcat` | 67 | `ispunct` | 75 | | |
| `strcmp` | 81 | `toupper` | 29 | | |
| `strncmp` | 101 | `tolower` | 29 | | |
| `strchr` | 57 | | | | |
| `strrchr` | 61 | | | | |
| `strstr` | 100 | | | | |
| **total** | **997** | **total** | **410** | **total** | **743** |

`atoi` calls `isspace` and `isdigit`, and `rand`, `atoi`, `qsort` and `bsearch` call the runtime's multiply,
so a program using them links those members too; `srand` links `rand`'s, which holds the state.
