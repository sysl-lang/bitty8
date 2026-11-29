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
`float`) after that. Not provided: `double`, `long long`, files and streams beyond the console, `scanf`,
locales, wide characters, time, signals, `errno` beyond what `strtol` needs.

## I/O

`putchar`, `getchar` and `exit` are assembly stubs over the TRAP services in `abi.md`:

```
putchar:  LD   D, [SP+2]     ; int putchar(int c)
          TRAP
          .byte 1            ; prints B; registers preserved
          RET                ; returns c in D
```

`puts` and `printf` write through service 3 (`write`) in chunks, so output is one trap per
chunk rather than one per character.

### `printf` subset

Conversions `%d %i %u %x %X %o %c %s %p %%`, the `l` length modifier for `long`, and flags `-`,
`0`, field width, and precision for `%s`. A `%` sequence outside this set is printed as-is.

## Memory allocation

`malloc` is a first-fit free list with a 2-byte size header per block, between `__heap_start`
and a guard 256 bytes below the current SP. `free` merges adjacent free blocks.

## Size budget

Target sizes, to be measured once the compiler exists: `crt0` under 64 bytes, `string.h`
complete under 1 KB, `printf` under 1.5 KB.
