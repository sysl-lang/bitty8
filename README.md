# bitty8

Bitty8 is a small 8-bit instruction set, simpler and more regular than the 6502, and this
repository is its toolchain, written in sysl: an assembler, a linker, an emulator, and a C
compiler that emits Bitty8 assembly with no LLVM anywhere.

The compiler is the point. It is written to stress sysl on a real compiler — lexing, a small
preprocessor, parsing, types, instruction selection for a machine whose `int` is a pair of bytes,
register allocation over four registers — and its code size feeds back into the instruction set's
open questions.

## The machine

Two 8-bit data registers A and B, which pair as a 16-bit D; two 16-bit pointers X and Y; a stack
pointer; 64 KB of little-endian memory. Every 8-bit ALU operation takes the same seven source
modes, including stack-relative `[SP+o]` with an unsigned offset; the eighth mode's slots hold the
16-bit operations on D, and all 256 opcodes sit on one page with no prefixes.
The full specification is [`docs/bitty8.md`](docs/bitty8.md).

## Layout

A sysl workspace of several projects:

| Directory | What it is |
| --- | --- |
| `isa/` | the opcode table, encodings, modes and flags — the one source of truth for everything below |
| `obj/` | the `.b8o` object and `.b8a` archive formats, written and read |
| `asm/` | the assembler library; `bin/b8as.sysl` is its command, `b8as in.s [-o out.b8o]` |
| `ld/` | the linker library; `bin/b8ld.sysl` is its command, `b8ld [-T map] [-o prog.bin] [--base] input…`, which writes the image with its map and symbol files, and a `prog.dbg` of line entries and function ranges when an input was compiled with `b8cc -g` ([`docs/object-format.md`](docs/object-format.md) § Debug information) |
| `ar/` | the archiver library; `bin/b8ar.sysl` is its command, `b8ar c\|t\|x lib.b8a [file…]` |
| `emu/` | the emulator library; `bin/b8emu.sysl` is its command, `b8emu prog.bin [--base 0xNNNN] [--root DIR] [--time SECONDS] [--clock HZ | --realtime] [--trace] [--max-steps N]`, which runs an image hosted, serving its system calls (files only beneath `--root`; the calendar time fixed by `--time`, else the host's; `docs/abi.md` § System calls), as fast as the host goes or paced to `--clock` cycles a second (`--realtime`: the machine's 300,000; § Running a program), and exits with its status, or 134 when it aborts; `b8emu --debug prog.bin` runs it under an instruction-level debugger with breakpoints, watchpoints and the linker's symbols ([`docs/debugger.md`](docs/debugger.md)) |
| `objdump/` | the object dumper library; `bin/b8objdump.sysl` is its command, `b8objdump file.b8o\|lib.b8a`; beside it `bin/b8nm.sysl`, `b8nm [-n] [-u] [-g] [-A] file…`, lists symbols as Unix `nm`, and `bin/b8size.sysl`, `b8size [-t] file…`, prints text, data and bss sizes as Berkeley `size` (`docs/object-format.md` § Tools) |
| `e2e/` | the whole toolchain in-process, from assembly source to a checked run, over `tests/asm/` |
| `cc/` | the C compiler — lexer, preprocessor, parser to a syntax tree with spans and diagnostics, a printer back to C, the type checker and the code generator to Bitty8 assembly (`docs/cc.md`); `bin/b8cc.sysl` is its command, a driver like `cc` — `b8cc [-c\|-S\|-E] [-o out] file…` compiles `.c`, assembles `.s` and links them with `.b8o` and `.b8a` files against a sysroot that `b8cc --make-sysroot DIR` builds from the sources it carries |
| `libccheck/` | the C library's tests run on Bitty8: the runner of yalibc's own suite (`libc/tests/` and the port's `libc/arch/bitty8/tests/`, a C program and its expected stdout, stderr, status and files each, the sweeps' and vectors' expectations computed by yalibc's oracles in `libc/tests/gen/`), at both widths of `int` with the peephole pass on and off, over each library build a program names (the whole library, the portable core, the small math tier) and with a binary32 `double` where it asks; and the tests that are the toolchain's — sizes, costs, the members a program links, the library's text, what `b8cc` emits — programs over `libc.b8a` run in the emulator through `cc`'s harness (`expect_run`) (`docs/libc.md` § Testing) |
| `rt/` | the runtime in assembly: `crt0` and the compiler's helpers, built into `libb8rt.b8a` (`docs/runtime.md`) |
| `rtcheck/` | builds `libb8rt.b8a` from `rt/` and `libb8host.b8a` from `sys/hosted/` in-process and runs every helper, `crt0` and `_sbrk` in the emulator, each result held to one captured once from host arithmetic — a sample written out case by case, the larger edge sets as digests (`docs/runtime.md` § Testing) |
| `sys/hosted/` | the emulator's system stubs in assembly — `_read`, `_write`, `_open`, `_close`, `_lseek`, `_isatty`, `_unlink`, `_rename`, `_exit`, `_abort`, `_sbrk` and `__b8_errno` — built into `libb8host.b8a` (`docs/abi.md` § Stubs) |
| `sys/none/` | the stubs of a machine with no system (`b8cc --make-sysroot --host none`): ENOSYS, a halting `_exit` and `_abort`, and `_sbrk` over a fixed heap (`docs/abi.md` § The none host) |
| `bench/` | seven C programs and `bench.py`, which counts the instructions each executes in the emulator, split between compiled C and hand-written assembly — the yardstick for code generation, with its baseline (`bench/README.md`) |
| `libc/` | **yalibc**, the C library, `libc.b8a` (`docs/libc.md`, `libc/README.md`) — a git submodule, its own repository [`edadma/yalibc`](https://github.com/edadma/yalibc) (ISC), pinned at the commit Bitty8 builds; § Getting the source: a portable core — `include/`'s header templates (`stddef.h`, `stdint.h`, `inttypes.h`, `stdbool.h`, `iso646.h`, `limits.h`, `float.h`, `stdarg.h`, `string.h`, `ctype.h`, `stdio.h`, `stdlib.h`, `math.h`, `assert.h`, `strings.h`, `endian.h`, `sys/socket.h`, `netinet/in.h`, `arpa/inet.h`, `libgen.h`, `search.h`, `fnmatch.h`, `regex.h`, `unistd.h`, `sys/types.h`, `sys/un.h`, `netinet/tcp.h`, `cpio.h`, `tar.h`, `langinfo.h`, …) and `src/` with their functions in plain C99, one file each under a directory for each header and `internal/` for what several share, reaching the system only through the port's `__port.h` — and `arch/bitty8/`, the Bitty8 port: `errno.h`, `fcntl.h`, `setjmp.h` and `sys/b8stubs.h`, `setjmp`/`longjmp`, the weak float hook and the decimal conversions' inner loops in assembly (§ Porting); a hosted program links `crt0.b8o prog.b8o libc.b8a libb8host.b8a libb8rt.b8a` |
| `docs/` | the ISA, the C ABI, the object format, the runtime helpers, the C library, the C compiler and the emulator's debugger |
| `tests/` | `tests/asm/`, assembly programs run end to end by `e2e/`; `tests/c/`, the C corpus, parsed, checked and printed (its prints, which clang accepted, in `tests/c/printed/`) and run behind drivers held to host clang's output, captured once; no test runs host clang (`docs/cc.md` § Testing) |

The parsers are written on [`parsing`](https://github.com/sysl-lang/parsing).

## Getting the source

`libc/` is a git submodule, [yalibc](https://github.com/edadma/yalibc), and `b8cc` reads its files while it
is compiled, so nothing builds without it. Clone with it:

```
git clone --recursive https://github.com/sysl-lang/bitty8.git
```

or, in a clone or worktree made without it, fetch it at the pinned commit:

```
git submodule update --init
```

Without it the build stops at `libc_sources.sysl` with `'.../libc' holds no file that 'glob = "*/**"'
matches` — an empty `libc/` is that message, and `git submodule update --init` is the cure.

A newer yalibc comes in by moving the pin: `git -C libc fetch`, `git -C libc checkout <commit>`, then
commit `libc` in Bitty8 with the suite green.

## Running a program

`sysl build .` builds every command beside its library (`asm/b8as`, `ld/b8ld`, `emu/b8emu`, …). Then, from
`tests/asm/`, a program in two objects goes from source to running output in four commands:

```
b8as main.s
b8as lib.s
b8ld -o prog.bin main.b8o lib.b8o
b8emu prog.bin
```

`b8as` writes `main.b8o` and `lib.b8o`; `b8ld` links them under the default memory map into the 64 KB
image `prog.bin`, with `prog.map` and `prog.sym` beside it; `b8emu` runs it hosted, so the program
prints `linked` and `b8emu` exits with the program's status, 6. `b8objdump lib.b8o` shows what the
assembler made.

`b8emu` runs a program as fast as the host goes, hundreds of times the machine's speed. To watch a game
or anything else that moves, run it at the machine's own clock:

```
b8emu prog.bin --realtime
b8emu prog.bin --clock 600000
```

`--realtime` paces it to the nominal 300,000 cycles a second (`docs/bitty8.md` § Timing, one cycle
an instruction), and `--clock HZ` to any positive rate — twice the speed above, or `--clock 1` to
watch one instruction a second. The emulator runs a millisecond's worth of cycles, then sleeps until
they are due, every deadline measured from the start, so the rate does not drift. A run that falls
behind (the host busy, the process stopped) catches up while it is less than 100 ms behind; further
behind, the lost time is forgiven and the run goes on at its clock rather than racing to make it up.
Only when instructions run changes: `clock()` still answers the cycles run, `--time`'s calendar still
advances by them, and a HLT nothing can wake still ends the run. Under `--debug` every run command
but `stepi` (and `step` without line information) is paced, from where it starts, so the time spent
at the prompt is not owed.

A C program goes the same way through `b8cc`, which compiles, assembles and links in one command once
a sysroot — `crt0.b8o`, `libc.b8a`, `libb8host.b8a`, `libb8rt.b8a` and the headers — is built:

```
b8cc --make-sysroot sysroot
b8cc --sysroot sysroot main.c util.c -o prog.bin
b8emu prog.bin
```

`B8_SYSROOT=sysroot` does for `--sysroot`; `-c`, `-S` and `-E` stop early, and `-nostdlib` with
`-T map` links a bare program (`docs/cc.md` § The driver). Plain `char` is unsigned, or signed with
`-fsigned-char`, and `int` is 16 bits, or 32 with `-mint32` — the options of the compiler's target
description (`docs/cc.md` § The target). A 32-bit `int` is a second ABI (`docs/abi.md` § The 32-bit
int) with a library of its own, so it gets a sysroot of its own:

```
b8cc --make-sysroot sysroot32 -mint32
b8cc -mint32 --sysroot sysroot32 main.c -o prog.bin
```

`-mdouble=32` makes `double` and `long double` binary32, as avr-gcc's option does, for programs where
size matters: a third ABI (`docs/abi.md` § The 32-bit double) whose library holds each double function
as its float one and prints and reads binary32, so a program of doubles links no binary64 code — a
`sin` links half the bytes and runs in a third of the instructions (`docs/libc.md` § The 32-bit
double). It composes with `-mint32`:

```
b8cc --make-sysroot sysroot-d32 -mdouble=32
b8cc -mdouble=32 --sysroot sysroot-d32 main.c -o prog.bin
```

`-mmath=small` keeps `double` binary64 but builds the library with the small math tier: the 27 double
transcendental functions in plain binary64 arithmetic with short polynomials, within 2 ulps (4 for
erfc, lgamma and tgamma), 38 837 bytes of code where the exact tier's are 63 139 — a `sin` links 3600
bytes of yalibc where it linked 7061, its large arguments reduced to DBL_MAX by a byte-wise Payne and
Hanek of its own (`docs/libc.md` § The small math tier):

```
b8cc --make-sysroot sysroot-small -mmath=small
b8cc -mmath=small --sysroot sysroot-small main.c -o prog.bin
```

A sysroot is built for a configuration (`docs/libc.md` § Configuration): a `key = value` file and
`-D key=value` settings over the defaults give `FOPEN_MAX`, `BUFSIZ`, the stream and `printf`
buffers, the heap's limits and the target, and `--host none` swaps the emulator's system stubs for
ones that fail with ENOSYS, halt on `exit` and keep `malloc` working on a fixed heap (`docs/abi.md`
§ The none host). The headers are written in for it, and `sysroot.conf` in the sysroot builds it
again byte for byte:

```
b8cc --make-sysroot small -D fopen_max=3 -D bufsiz=16 -D stream_buffer=8
b8cc --make-sysroot bare --host none -D heap_top=0xC000
b8cc --make-sysroot again --config small/sysroot.conf
```

## Debugging a program

`b8emu --debug prog.bin` stops before the first instruction and reads commands from stdin — `break`,
`watch`, `continue`, `step`, `next`, `finish`, `bt`, `regs`, `set`, `x`, `print`, `disas` — naming
places by the symbols in the `prog.sym` beside the image:

```
b8emu --debug prog.bin --input in.txt
(b8) break add
(b8) continue
(b8) finish
```

The program's own input comes from `--input`, its output is interleaved with the debugger's, and
`--commands FILE` runs a script of commands first.

A program built with `b8cc -g` has a `prog.dbg` beside it, and the debugger then works by source line:
locations are also `FILE:LINE` or a bare `LINE`, every stop shows its function, `file:line` and the
line's text, `step` and `next` go a line at a time (`stepi` and `nexti` an instruction), and `list`,
`info line`, `info source` and `bt` are there:

```
b8cc -g --sysroot sysroot main.c -o prog.bin
b8emu --debug prog.bin
(b8) break main.c:9
(b8) continue
breakpoint 1
fact (main.c:9)
9	    return n * fact(n - 1);
=> 0x0054 <fact.L3+0>  LD X, [SP+2]
(b8) bt
```

Without a `.dbg` debugging is at the instruction level. The commands and what each stop reports are
in [`docs/debugger.md`](docs/debugger.md).

## Status

The assembler, archiver, linker, emulator and object dumper run assembly programs end to end. The C
compiler reads C99 — preprocessor included — type-checks it at Bitty8's widths and generates Bitty8
assembly for it: integers up to `long long` (64 bits, held on the stack, with its multiply, divide and
shifts in `libb8rt.b8a`), `float`, `double` and `long double` (IEEE binary32 and binary64, every
operation and conversion an IEEE soft-float helper in `libb8rt.b8a`, written in Bitty8 assembly and
checked bit for bit against results captured once from the host's arithmetic; the `float` helpers
work on a 24-bit significand of their own, in members a program of floats links without any
binary64 code; under `-mdouble=32`, `double` and `long double` are binary32 too, with a library of
their own whose whole `.text` is 60 488 bytes against the default's 149 323), pointers, arrays, structs, unions and bit-fields,
static data, every statement and
calls by value and through pointers, variadic definitions, every program held to host clang's output, captured once,
and to itself compiled without the peephole pass, which makes the code a sixth smaller. The C
library has `string.h`, `ctype.h`, `stdio.h` (streams, files and the `printf` family, `%lld`, `%jd`
and the floating conversions `%f %e %g %a` among them, exact to the last digit and linked only by a
program that may print a floating value), `errno.h`, `stdlib.h` (`strtoll` and the other `long long`
functions, and `strtod` and `strtof`, correctly rounded from any number of digits), `math.h` (the exact
and correctly rounded functions — rounding, remainders, `sqrt`, `fma`, the exponent and sign functions —
and the transcendental ones — exponentials, logarithms, `pow`, `cbrt`, `hypot`, the trigonometric and
hyperbolic functions and their inverses, `erf`, `erfc`, `lgamma`, `tgamma`, each within 1 ulp with
every argument reduced exactly — in double, float and long double forms, the float ones computed in
float arithmetic so a program of floats does no double arithmetic, and its macros), `stdint.h`,
`inttypes.h`, `limits.h`,
`float.h`, `setjmp.h` and `assert.h`, and POSIX.1-2024's functions that need no system — `strings.h`,
`endian.h`, `arpa/inet.h` (`inet_pton`, `inet_ntop`) with `netinet/in.h` and `sys/socket.h`'s
address types, `libgen.h`, `search.h`, `fnmatch.h`, `regex.h` (basic and extended regular
expressions, POSIX's leftmost-longest matching), `unistd.h`'s `getopt`, `getline`, `asprintf`,
`fmemopen`, `open_memstream`, `setenv`, `drand48`, `posix_memalign`, `strdup`, `strlcpy`, `gmtime_r`,
`strptime` and their fellows, C23's `timegm`, `sys/types.h`, `sys/un.h`, `netinet/tcp.h`, `cpio.h`,
`tar.h`, `dlfcn.h`, `ndbm.h`, `utmpx.h`, `pwd.h`, `grp.h` (no object to load, empty databases), `unistd.h`'s `sysconf` and `confstr`, and the locale objects (`locale_t`, `newlocale`, the
`_l` functions, `langinfo.h`) — and those over the system stubs: `unistd.h`'s
`read`, `write`, `close`, `lseek`, `isatty`, `unlink`, `_exit` and `sleep`, `fcntl.h`'s `open` and
`creat`, `fileno` and `fdopen`, and `time.h`'s `clock_gettime`, `clock_getres`, `clock_nanosleep`,
`nanosleep` and `timespec_get`, `sys/stat.h`'s `fstat`, `stat` and `lstat`, and `unistd.h`'s
`pathconf` and `fpathconf`. It is **yalibc**, a portable core in plain C99 over the system
stubs with a small porting interface (`docs/libc.md` § Porting); the Bitty8 port adds `setjmp`,
`longjmp`, the weak float hook and the decimal conversions' inner loops in assembly, and the core's
own C for those loops is tested alone too. It is compiled by `cc` and checked by `libccheck`, which
runs yalibc's own suite — C programs and their expected results, the computed ones written by yalibc's
oracles, many captured once from the host's C library — and the toolchain's own tests.

## License

ISC
