# The Bitty8 C compiler

`cc/` is the C compiler, module `sh.sysl.bitty8.cc`: C17 source (C99 with `-std=c99`, § C17) to a syntax tree with a span on
every node, a type for every declaration and expression, a report of every error, and Bitty8
assembly (`asm.md`) that follows the ABI (`abi.md`). Its command, `bin/b8cc.sysl`, is a driver like
`cc`: it compiles, assembles and links (§ The driver).

```
b8cc --make-sysroot sysroot
b8cc --sysroot sysroot main.c util.c add.s -o prog.bin
b8emu prog.bin
```

## The driver

```
b8cc [-c|-S|-E] [-o out] [-I dir] [-D name[=value]] [-U name] [-O0|-O1] [-g]
     [-std=c99|-std=c11|-std=c17] [-fsigned-char|-funsigned-char] [-mint16|-mint32] [-mdouble=32|-mdouble=64]
     [-mmath=small|-mmath=exact] [-T map] [--base] [-nostdlib] [--sysroot dir] [-v] file…
b8cc --make-sysroot dir [--config file] [-D key=value] [--host emu|none] [-O0|-O1]
     [-fsigned-char|-funsigned-char] [-mint16|-mint32] [-mdouble=32|-mdouble=64]
     [-mmath=small|-mmath=exact] [-v]
```

A `.c` file is compiled, a `.s` file assembled, and `.b8o` objects and `.b8a` archives go to the
linker as they are; any other name is an error. The inputs may be mixed and are linked in the order
given. A hosted link — the default — is

```
<sysroot>/crt0.b8o <inputs> <sysroot>/libc.b8a <sysroot>/libb8host.b8a <sysroot>/libb8rt.b8a
```

the line `libc.md` gives, under the default memory map, and writes the image (`a.out.bin` without
`-o`) with its map and symbol files beside it, and its debug file when an input carries debug
information, as `b8ld` does (`object-format.md` § Outputs).

| Option | What it does |
| --- | --- |
| `-c` | compile or assemble each input to a `.b8o` beside it (`a.c` → `a.b8o`); no link |
| `-S` | compile each `.c` input to assembly beside it (`a.c` → `a.s`), exactly what `compile_file` writes |
| `-E` | preprocess each `.c` input to stdout, or to the `-o` file: one source line per output line, tokens a space apart |
| `-o out` | the one output; with `-c`, `-S` or `-E` and more than one input it is an error, as with clang |
| `-I dir` | a search directory for `#include`, in order; the sysroot's `include/` is searched after them |
| `-D name`, `-D name=value` | `#define name 1`, `#define name value`, before the first line of every file |
| `-U name` | `#undef name`, in its place among the `-D`s |
| `-O1`, `-O0` | the peephole pass on (the default) or off (§ The peephole pass), which is also `compile_file(…, optimize = false)` in the library; for `--make-sysroot`, the `-O` of `libc.b8a` |
| `-g` | line entries and function ranges for every `.c` input (§ Debug information), which `-S` shows as directives, `-c` keeps in the object's debug section and a link gathers into `prog.dbg`; the instructions are the same as without it. `.s` inputs keep whatever `.loc` directives they hold. `--make-sysroot` builds `libc.b8a` without it |
| `-std=e` | the edition of C every `.c` input is read as: `c17` (the default; also `c18`, `iso9899:2017`, `iso9899:2018`), `c11` (`iso9899:2011`) or `c99` (`iso9899:1999`); the last of them wins (§ C17). Any other value — a GNU dialect among them — is an error naming those taken. `--make-sysroot` takes none: it builds the library as C17 |
| `-fsigned-char`, `-funsigned-char` | plain `char` signed, or unsigned (the default), for every `.c` input (§ The target); the last of them wins. `--make-sysroot` builds `libc.b8a` with it |
| `-mint32`, `-mint16` | `int` 32 bits, with `size_t` and `ptrdiff_t` `unsigned short` and `short`, or 16 (the default), for every `.c` input (§ The target, `abi.md` § The 32-bit int); the last of them wins. `--make-sysroot` builds its whole library for it, and the sysroot must then be one built with the same option |
| `-mdouble=32`, `-mdouble=64` | `double` and `long double` binary32, four bytes, or binary64 (the default), for every `.c` input (§ The 32-bit double, `abi.md` § The 32-bit double); the last of them wins, and it composes with `-mint32`. `--make-sysroot` builds its whole library for it (`libc.md` § The 32-bit double), and the sysroot must then be one built with the same option |
| `-mmath=small`, `-mmath=exact` | the C library's small math tier, or its exact one (the default): the `double` transcendental functions in plain binary64 arithmetic, some 60% of the exact tier's code, within 2 ulps (4 for erfc, lgamma and tgamma) (`libc.md` § The small math tier); the last of them wins, and it composes with `-mint32`. A unit compiled with it predefines `__B8_MATH_SMALL__` and imports `__b8_math_small`, which only a library of the tier defines; `--make-sysroot` builds its library for it, and the sysroot must then be one built with the same option. Under `-mdouble=32` it is accepted and changes nothing: every `double` function is already its `float` one |
| `--config file`, `-D key=value`, `--host emu\|none` | `--make-sysroot` only: the sysroot's configuration file, one setting of it, and its system stubs (§ The sysroot, `libc.md` § Configuration); `--config` and `--host` anywhere else are errors naming `--make-sysroot` |
| `-T map`, `--base` | the linker's memory map and stored-range image, as `b8ld` takes them; `--base` prints `base 0xNNNN` |
| `-nostdlib` | a bare link: no `crt0.b8o` and no archive, so the inputs bring their own start code (and a `-T` map) |
| `--sysroot dir` | where `crt0.b8o`, the three archives and `include/` are (§ The sysroot) |
| `-v` | each step on stderr: `preprocess`, `compile`, `assemble`, `read`, the whole `link` line, each `write` |

Of `-E`, `-S` and `-c` the earliest stage wins. `-I`, `-D` and `-U` take their value joined
(`-DNDEBUG`) or as the next argument. The `-D` and `-U` lines are read as a file of their own,
`<command line>`, so a bad one is reported there; a second `-D` of a name with another body is the
redefinition C99 §6.10.3p2 forbids, an error as in a source file, where clang only warns.

`-c` and `-S` take only sources, and `-S` and `-E` only C; an input a stage cannot take is an error.
Every intermediate stays in memory. Every diagnostic names its file — the compiler's and the
assembler's are rendered against the file, the linker's name the input that uses an undefined
symbol, and a read, map or write failure names the path. Any error means exit status 1 and no file
written: the outputs are written only once every stage has succeeded, and if one of them cannot be
written the ones already written are removed. Unknown options, missing values, missing files and no
input at all are errors. A link with no debug information removes a `prog.dbg` an earlier link left
beside the image, once the other outputs are written, since it would describe another program.

The command is `drive(args, out, err, env_sysroot)` in the library, which the tests call; the
program passes `B8_SYSROOT`'s value.

## The sysroot

```
DIR/crt0.b8o
DIR/libb8rt.b8a      every source of rt/, crt0 among them (runtime.md)
DIR/libb8host.b8a    the system stubs: sys/hosted/ (the emulator's, --host emu) or sys/none/ (abi.md § Stubs)
DIR/libc.b8a         yalibc: libc/src/ compiled by this compiler at the given -O, with libc/arch/bitty8/ (libc.md)
DIR/include/         libc/include/ and libc/arch/bitty8/include/: the C library's headers, written in for the configuration, and b8config.h
DIR/sysroot.conf     the configuration it was built with, which builds it again
```

`b8cc --make-sysroot DIR` builds it. Every source it is built from — `rt/`, `sys/hosted/`,
`sys/none/`, `libc/src/`, `libc/include/` and `libc/arch/bitty8/` — is carried in the binary, each
directory read whole while the compiler is compiled (`embed_dir`), so the compiler alone makes a
sysroot, with no checkout. The member order is declared, file by file, in the code that builds each
archive (`RT_MEMBERS`, `STUBS`, the lists of `libc_sources.sysl`), and the suite holds every file
under those directories to being listed there: a file added and named nowhere turns it red, and a
name with no file is refused naming its path. The archives are built by the code the tests link with
(`crt0_source`, `hosted_archives` and `libc_members` in the library), so a test's program and a
`b8cc` program link the same bytes; the runtime and stub archives are byte for byte the ones
`b8ar c` makes of their sources.

The sysroot is built for its **configuration** (`libc.md` § Configuration, `sysroot_config.sysl`):
the defaults, then `--config`'s file, then the command line's `-O`, `-f…-char`, `-mint…`, `-mdouble=…`, `-mmath=…`, `--host`
and `-D key=value` settings in the order given, so an option beats the file wherever it stands and
of two options the later wins. A refused setting is an error naming the file and line, or the
option, and writes nothing; `-v` names the options and every setting that is not the default
(`(-O1 --host none bufsiz=64)`). With `-mint32`, `libc.b8a` takes its `setjmp`, `longjmp` and
`__b8_int32` members from `libc/arch/bitty8/src/int32/` and `libb8host.b8a` its `__b8_errno` and `_sbrk` from
`sys/hosted/int32/` (`abi.md` § The 32-bit int). With `-mdouble=32` (`double = 32`), `libc.b8a` leaves
out every binary64 source, holds each double and `l` function as its float one under a second name,
and takes `__b8_double32` from `libc/arch/bitty8/src/double32/` (`libc.md` § The 32-bit double).
With `-mmath=small` (`math = small`), `libc.b8a` takes the double transcendental functions and their
cores from `libc/src/math/small/` in place of the exact tier's, members of the same names, and
`__b8_math_small` from `libc/arch/bitty8/src/mathsmall/`; `sysroot.conf` says `math = small` and
`b8config.h` defines `__B8_CONFIG_MATH_SMALL` and refuses a unit not compiled with the option
(`libc.md` § The small math tier). An exact sysroot's two files are what they were before the key: the
eight default sysroots and `-mdouble=32`'s are byte for byte those of the compiler before it. Under
`-mdouble=32` the key changes no file but `sysroot.conf`.
`crt0.b8o` and `libb8rt.b8a` are the same for every configuration. `libb8host.b8a`'s `_sbrk` is written with the configuration's `sbrk_margin` (emu) or
`heap_top` (none) in its `.equ` line.

**The headers are written in, not switched.** `limits.h`, `stdint.h`, `stddef.h`, `stdio.h`,
`stdlib.h`, `string.h` and `sys/b8stubs.h` are templates under `libc/include/` (the last under
`libc/arch/bitty8/include/`) whose `@NAME@`s `libc_include(config)` replaces with the configuration's
values (`header_values`): the configuration header's name, `b8config.h`, the `int`'s width,
`int16_t`'s, `intptr_t`'s, `size_t`'s and `ptrdiff_t`'s types, the limits whose type goes with the
`int`, and `BUFSIZ`, `FOPEN_MAX` and `FILENAME_MAX`. No header tests `__SIZEOF_INT__` to choose a
value; `limits.h` still tests `__CHAR_UNSIGNED__` for `CHAR_MIN` and `CHAR_MAX`, since plain `char`
is the unit's choice and the library works with either (§ The target). `b8config.h` holds every
setting as a `__B8_CONFIG_` macro, which the port's `libc/arch/bitty8/src/__port.h` hands the library
its buffer sizes from (`libc.md` § Porting), and
refuses with `#error` a unit compiled for the other `int` or the other `double` than the sysroot's
(`math.h` alone tests `__SIZEOF_DOUBLE__`, for `HUGE_VAL`). The library is compiled
over the same generated headers it is installed with, in the suite as in `--make-sysroot`.

With no configuration, every option combination (`-O0`/`-O1`, `-mint16`/`-mint32`,
`-funsigned-char`/`-fsigned-char`) gives `crt0.b8o` and the three archives byte for byte what the
compiler gave before there was a configuration; only the headers' text differs (the values written
in where `#if __SIZEOF_INT__` chose them, `typedef unsigned int size_t;` where `__SIZE_TYPE__` was,
`#include <b8config.h>` in each written-in header, and the new `b8config.h`).

A link finds the sysroot from `--sysroot`, then from the environment variable `B8_SYSROOT`; with
neither, a hosted link is an error naming both. A compile needs none, but uses its `include/` when
one is given. `-nostdlib` needs none.

## The front end

| File | What it does |
| --- | --- |
| `files.sysl` | `FileReader` (how `#include` reads a file; `MemoryFiles` for tests) and `Sources`: `parsing`'s `SourceSet`, one offset space over every file read (rendered by `Report.render_in` against the file each diagnostic is in, under the place `#line` presumes; its marks are the set's own), beside each file's text with its trigraphs replaced and its line splices taken out, which the lexer reads, and `where` (the presumed place) |
| `lex.sysl` | source text to preprocessing tokens; comments, trigraphs and line splices (undone before lexing, with every offset mapped back to the written text), identifiers with universal character names |
| `annex_d.sysl` | the characters C99's Annex D lets an identifier hold, and its digits |
| `pp.sysl`, `pp_if.sysl` | the preprocessor, and the `#if` expression evaluator |
| `literals.sysl`, `ctoken.sysl` | the values of constants, C's escapes, and preprocessing tokens to the parser's tokens |
| `ast.sysl` | the syntax tree |
| `parse*.sysl` | the parser: declarations, expressions (Pratt), statements |
| `print.sysl` | the tree back to C |
| `target.sysl` | the target description: the widths, plain `char`'s sign and the rest of the ABI the compiler reads (§ The target) |
| `types.sysl` | C types at the target's widths: promotions, conversions, compatibility, composite types, sizes |
| `check*.sysl` | the type checker: declarations and scopes, expressions and constants, statements |
| `gen.sysl`, `gen_expr.sysl`, `gen_long.sysl`, `gen_llong.sysl`, `gen_data.sysl` | the code generator: functions and statements, expressions, `long` and `unsigned long`, `long long` and `unsigned long long`, objects and initializers |
| `libc_sources.sysl` | the C library's sources and header templates, carried in the binary, `libc_include` writing the headers in for a configuration, and `libc_members`, `libc.b8a`'s members compiled |
| `sysroot_config.sysl` | a sysroot's configuration: `SysrootConfig` and `Tunables`, the `key = value` file (`parse_config`), one setting (`apply_setting`), `sysroot.conf` and `b8config.h` (`libc.md` § Configuration) |
| `sysroot.sysl` | the hosted link's pieces (`crt0_source`, `hosted_archives`) and `sysroot_files` |
| `driver.sysl` | the `b8cc` command line: `parse_args`, `drive` |

`parse_file(reader, path, dirs)` runs the parse and answers the tree, the files read and the report;
`parse_text(name, text)` does the same for one in-memory file. `show_unit` prints a tree as C.
`check_file` and `check_text` parse and then type-check (a unit with parse errors is not checked) and
answer the parse and the checker: its symbols, its record and enum tables, every expression's type,
constant value and symbol, and the diagnostics of both. `typed_of(e)` finds what an expression was
given by the identity of its node, and `sym_declared(d)` the symbol a declarator declared: a macro's
body gives every expression it expands to the span of the macro's name, so a span alone names no one
expression (`typed_at(span)` answers the outermost). `compile_file` and `compile_text` go on to
generate code.

The printed C is fully parenthesised — `a + b * c` prints as `(a + (b * c))` — so it shows how the
parser grouped every expression. Printing, reading the print back and printing again gives the same
text, and the tests hold each print whole to a literal that clang accepted when it was captured
(`clang -fsyntax-only -std=c99 -pedantic-errors`; § Testing).

## The preprocessor

- `#include "file"` searches the including file's directory, then the search directories;
  `#include <file>` searches the search directories only. A computed `#include MACRO` works.
  Includes nest at most 64 deep; past that the diagnostic names the include cycle if there is one.
  `#pragma once` is honoured.
- Object-like and function-like `#define`, `#undef`, `#` and `##` with placemarkers, rescanning,
  and the no-recursion rule by hide sets (Prosser's algorithm). Every example of C99 §6.10.3.5 gives
  what `clang -E` gives.
- `#if`, `#ifdef`, `#ifndef`, `#elif`, `#else`, `#endif`; `defined X` and `defined(X)`; integer
  constant expressions in 64 bits, signed and unsigned as C99 says, with no complaint about an
  operand that is never evaluated.
- **Variadic macros** (§6.10.3): `#define f(a, ...)` and `#define g(...)`, `__VA_ARGS__` in the body
  standing for the arguments the `...` gathered, commas and all, with `#__VA_ARGS__` and `##` as for
  any parameter; §6.10.3.5's example 7 gives what `clang -E` gives. A call with no argument for the
  `...` (`f(1)`) is taken as clang takes it, with `__VA_ARGS__` empty, and warned of — `no argument
  was given for the '...' of macro 'f'` — since C99 asks for one; fewer than the named parameters is
  an error (`macro 'f' takes at least 1 argument, but 0 were given`). `__VA_ARGS__` anywhere but a
  variadic macro's body — another body, the text, a parameter's or a macro's name — is an error
  (`'__VA_ARGS__' can appear only in the body of a variadic macro`, §6.10.3p5), and so is a `...`
  that does not end the parameter list.
- **`#line digits` and `#line digits "name"`** (§6.10.4), the tokens macro-expanded first: the line
  after it is presumed to be line `digits` of `name`, or of the name in force. `__LINE__`,
  `__FILE__`, a `-g` line entry, the place `Sources.where` names and a **rendered diagnostic** follow
  it, as clang's do: the heading and the gutter say the presumed file and line
  (`--> util.c:40:9`, `40 | int x = ;`) while the quoted text and the caret stay the text read. The
  marks are `parsing`'s (`SourceSet.mark` for a name, `renumber` for `#line digits` alone), kept per
  input, so a header's `#line` ends with the header and the includer after its `#include` is named by
  its real place. `#line 5 ""` names the file the empty string (`__FILE__` is `""`, a diagnostic
  reads `:7:9`), which a later `#line 9` keeps and a later `#line 3 "b.c"` replaces. The GNU form
  `# 40 "x.c"` is not accepted. The digits are decimal even with a leading 0, which is
  warned of (`'#line' reads '010' as decimal, not octal`); 0 and past 2147483647 are errors (`the
  line number of '#line' must be from 1 to 2147483647, not 0`), and so are a number that is not
  plain digits, a file name that is not a narrow string literal, and anything after it.
- `#error`; `#pragma` and `_Pragma("…")` are dropped; `__FILE__` and `__LINE__`.
- `preprocess(reader, path, dirs, predefined, target)` reads the target's predefined macros first,
  as the file `<built-in>` (§ The target), then `predefined`, as the file `<command line>`: the
  driver's `-D` and `-U` lines, which may undefine or redefine a predefined macro. `parse_file`,
  `check_file` and `compile_file` pass both on. A character constant in `#if` has the value it has in
  the program: `'\xff'` is -1 where plain `char` is signed, as with clang.

## The target

Every fact of the ABI the compiler reads rather than assumes is a field of one value, `Target`
(`target.sysl`), made by the driver from its options and passed down as the `-D` lines are:
`preprocess` predefines its macros and keeps it with the tokens, the parse carries it, `check_parsed`
checks by it, and the generator reads it from the checked unit. Nothing at module level holds one.
`default_target()` is `abi.md`'s ABI; the library functions take a `target` argument that defaults
to it.

| Field | Default | What reads it |
| --- | --- | --- |
| `char_signed` | false | `-fsigned-char`/`-funsigned-char`: plain `char`'s values, promotion and extension, a character constant's value, a plain `char` bit-field's sign, `#if`, `__CHAR_UNSIGNED__` |
| `short_size`, `int_size`, `long_size`, `long_long_size` | 2, 2, 4, 8 | `-mint32`/`-mint16` (`int_size` 4 or 2): every integer width and size, the integer promotions (to `int` when it holds every value), the usual arithmetic conversions (`unsigned int` meeting `long` is `long` when `long` is wider, `unsigned long` when not; an unsigned type meeting `long long` is `unsigned long long` only when as wide), an integer constant's type, an enumerator's range, the widest bit-field of a type, constant folding; the generator holds every 4-byte integer in X:D and every 8-byte one on the stack |
| `ptr_size` | 2 | a pointer's size; the largest object, and the address space a too-large one is refused for |
| `short_align`, `int_align`, `long_align`, `long_long_align`, `ptr_align` | 1, 1, 1, 1, 1 | held for layout to come; anything but 1 is refused |
| `size_type`, `ptrdiff_type` | `unsigned int`, `int` | the type of `sizeof` and `__builtin_offsetof`, and of a pointer difference; the comparison of two pointers. `-mint32` makes them `unsigned short` and `short` |
| `arg_slot` | 2 | an argument's slot on the stack, named or variadic (its size rounded up to it), and `va_arg`'s step (the size of the type's promotion, rounded up) |
| `float_size`, `double_size`, `long_double_size` | 4, 8, 8 | IEEE binary32, binary64 and binary64 again (clang's MSP430 `long double`); `-mdouble=32` makes the last two 4 (`with_double_size`). A floating type of four bytes is binary32 whichever it is (`Target.single`): `sizeof`, layout, a constant's rounding and folding, the predefined `__DBL_*__` and `__LDBL_*__`, and the generator's homes and helpers (§ Floating types, § The 32-bit double) |
| `float_align`, `double_align`, `long_double_align` | 1, 1, 1 | as the integer alignments |
| `wchar_type`, `wint_type` | `unsigned int`, `unsigned int` | the type of a wide character constant and of a wide string's elements, which arrays a wide string initializes, `__WCHAR_*__`, `__WINT_*__`, and `stddef.h`'s `wchar_t` and `stdint.h`'s `WCHAR_*`/`WINT_*`. `-mint32` makes `wchar_t` `unsigned short`, so it stays 16 bits; `wint_t` stays `unsigned int` |

`target_problem(t)` says why the compiler cannot generate for `t`, naming the first field it refuses,
and `check_parsed` gives a unit with such a target that one diagnostic, `this target is refused: …`,
and generates nothing. Today it refuses: `int` of any size but 2 or 4; `short` other than 2,
`long` other than 4 and `long long` other than 8; pointers other than 2 (`the address space is 16 bits`); a `float` other
than 4, a `double` other than 8 or 4, a `long double` of another size than `double`'s (`float is IEEE
binary32`, …); any alignment but 1; a
`size_t` that is not the unsigned type, or a `ptrdiff_t` that is not the signed type, as wide as a
pointer (so a 4-byte `int` beside the default's `unsigned int` `size_t` is refused); an argument slot
other than 2. The driver's options are plain `char`'s sign, `int`'s width and `double`'s,
`with_int_size(t, n)` setting `int_size` and the `size_t` and `ptrdiff_t` that go with it and
`with_double_size(t, n)` both `double` sizes; every combination is allowed.

**A 32-bit `double` (`-mdouble=32`)** is `abi.md` § The 32-bit double, as avr-gcc and clang give
`-mdouble=32` for avr. `double` and `long double` are binary32, four bytes, and stay types of their own
(a `long double *` is not a `double *`; the usual arithmetic conversions still rank them). The
generator needed no new path: `is_float` is "a binary32 floating type", so a `double` is held in X:D,
passed, returned and computed exactly as a `float` is, by the `sf*` helpers, and a conversion between
two binary32 types does nothing; `float`'s default argument promotion is still to `double`, now four
bytes, and `va_arg(ap, double)` reads four. Constants are rounded once to binary32
(`float_constant(text, target)`), folding is in `f32`, and a constant past binary32's range draws
clang's warning naming the type (`magnitude of floating-point constant too large for type 'double';
maximum is 3.40282347E+38`). The predefined `__SIZEOF_DOUBLE__` and `__SIZEOF_LONG_DOUBLE__` are 4
and the `__DBL_*__` and `__LDBL_*__` families binary32's, each line what `clang --target=avr
-mdouble=32 -dM -E` gives (`target_double32_predefines_avrs_double_macros`). Each unit compiled with
it imports `__b8_abi_double32`, which only a library built for it defines (`__b8_double32.s`), so it
will not link with a binary64 library; with `-mint32` it imports both marks. The default target's
output is byte for byte what it was: every member of the eight default sysroots was compared before
and after. A program of doubles then links no binary64 code (`libc.md` § The 32-bit double).

**A 32-bit `int` (`-mint32`)** is `abi.md` § The 32-bit int. `short` stays 16 bits, `long` 32 and
pointers 16, so `int` and `long` have one width: `unsigned int` meeting `long` is `unsigned long`
(C99 §6.3.1.8, `long` not holding every `unsigned int`), and every narrower type, `unsigned short`
among them, promotes to `int`. **`size_t` is `unsigned short` and `ptrdiff_t` `short`**: both must
be as wide as a pointer, which C99 allows (§7.17 asks only for an unsigned and a signed integer type,
§7.18.3 for a `SIZE_MAX` of 65535 or more), and which is what GCC's H8/300 port gives `-mint32` in
its 16-bit-pointer mode. So `sizeof` answers an `unsigned short`, which promotes to `int`:
`sizeof(a) - 5 > 0` is false for a 4-byte `a`. An integer constant's type follows the widths: `40000`
and `'a'` are `int`, `0x80000000` `unsigned int`.

The generator needed no new code paths for it: `is_long` is "an integer type 4 bytes wide", so an
`int` is loaded, stored, passed, returned, compared, switched on and computed exactly as a `long` is
(X:D, `gen_long.sysl`), and a 16-bit-wide type works in D as before. What changed is where the
16-bit code had used `int` as "a word": the operand of unary `-`, `~` and `+` is converted to its
promotion first (a `short` is widened into X:D); `++`/`--` of a type narrower than 32 bits steps in D
and converts the word back; a truth value (`!`, `&&`, `||`, a comparison) clears X; `main`'s implicit
0 is X:D; a shift count is converted to a word (`t_word()`, `unsigned short`), not to `int`; a
`long` switch reloads its words as words; `va_arg` of a type narrower than `int` steps by its
promotion's slot. Every one of these generates the same instructions as before for the default
target, which is how the default's output stays byte for byte what it was.

Each unit compiled with `-mint32` imports `__b8_abi_int32` (a `.global` with no definition), which
only a library built for a 32-bit `int` defines (its member `__b8_int32.s`), so linking such a unit
with a 16-bit library is refused: `'__b8_abi_int32' is undefined; it is used by t.b8o`. The other way
is not caught: a 16-bit unit carries nothing (its output is what it always was), so nothing tells it
from hand-written assembly, and a 16-bit unit linked with a 32-bit library links and misreads its
`int` arguments. `--make-sysroot` builds its library for the target its options give, `-fsigned-char`
and `-mint32` alike; a sysroot holds one library, so each target gets its own sysroot.

**The predefined macros** are gcc's and clang's names with the values clang gives `--target=msp430`,
which has the default's widths (the tests hold the whole list, either way plain `char` goes, to
clang's `-dM -E` lines, captured once): `__CHAR_UNSIGNED__` (only
when plain `char` is unsigned), `__CHAR_BIT__`, `__SIZEOF_SHORT__`, `__SIZEOF_INT__`,
`__SIZEOF_LONG__`, `__SIZEOF_LONG_LONG__`, `__SIZEOF_POINTER__`, `__SIZEOF_SIZE_T__`,
`__SIZEOF_PTRDIFF_T__`, `__SCHAR_MAX__`, `__SHRT_MAX__`, `__INT_MAX__`, `__LONG_MAX__`,
`__LONG_LONG_MAX__`, `__SIZE_MAX__`, `__PTRDIFF_MAX__`, `__SIZE_TYPE__` and
`__PTRDIFF_TYPE__`; for the floating types `__SIZEOF_FLOAT__`, `__SIZEOF_DOUBLE__`,
`__SIZEOF_LONG_DOUBLE__`, `__FLT_RADIX__`, `__DECIMAL_DIG__`, and for each of `FLT`, `DBL` and `LDBL`
the fifteen `__FLT_MANT_DIG__` … `__FLT_HAS_QUIET_NAN__` (`_DIG`, `_DECIMAL_DIG`, `_MIN_EXP`,
`_MIN_10_EXP`, `_MAX_EXP`, `_MAX_10_EXP`, `_MAX`, `_NORM_MAX`, `_MIN`, `_EPSILON`, `_DENORM_MIN`,
`_HAS_DENORM`, `_HAS_INFINITY`), spelled as clang spells them. `__FLT_EVAL_METHOD__` is 0; clang
keeps it as a built-in macro that `-dM` does not list, and `clang --target=msp430 -E` expands it to
0. Before the target there were none (`__FILE__` and `__LINE__` are the preprocessor's own).

**The macros of §6.10.8** come first in the target's list: `__STDC__` 1, `__STDC_VERSION__`
201710L (201112L under `-std=c11`, 199901L under `-std=c99`), **`__STDC_HOSTED__` 0** — b8cc claims a conforming *freestanding* implementation, not a hosted
one — and `__DATE__` (`"Mmm dd yyyy"`, the day padded with a space) and `__TIME__` (`"hh:mm:ss"`) of
the translation's start, `Target.epoch` in seconds since 1970-01-01 UTC. The driver sets it from
`SOURCE_DATE_EPOCH` in the environment when that is set (UTC; a value that is not a count of seconds
is refused), so a build is reproducible, and from the clock otherwise; every other target says the
epoch itself. A source file or header may not `#define` or `#undef` any of the five (`'__STDC__'
cannot be defined as a macro`, `'__STDC__' cannot be undefined`, C99 §6.10.8 p4), nor from C11 on a conditional-feature macro, defined or not (§ C17); `-D` and `-U`
may, as they may every predefined macro. `limits.h` gives `CHAR_MIN` and `CHAR_MAX` by `__CHAR_UNSIGNED__`, and `float.h` every
characteristic from the floating macros (`libc.md` § float.h).

**The C library is built for the sysroot's target and is right under either `char`.** The members
whose code differs when compiled signed are those that load a plain `char`; each only tests it
against zero, compares it for equality with another `char` or an ASCII constant, hands it to a ctype
function (where a negative value is in no class, as a byte from 0x80 up is), copies it or converts
it to `unsigned char`. `strcmp`, `strncmp` and `memcmp` compare as `unsigned char` (C99 §7.21.4), so
they compile alike. The tests compile the whole library both ways and run programs over it, each
held to host clang's output with the same option, captured once.

**With the default target the output is what it was before there was one**: both sysroots, and
`-S` and `-c` of every `tests/c` program, byte for byte against the previous compiler, apart from
the headers' text (`limits.h`, `stdint.h`, `stddef.h`, `sys/b8stubs.h`, a comment in `setjmp.h`, and `size_t`'s typedef,
now `__SIZE_TYPE__`, in `stdio.h`, `stdlib.h` and `string.h`). The suite pins the library's bytes at
`-O0` and `-O1`.

**Every program the suite runs also runs with `-mint32`**, with the peephole pass on and off over a
library built the same way (`expect_run` and `expect_files` run every width themselves). The host's
`int` is 32 bits as well, so its output, captured once, is the literal there too; its `long` is 64,
so where the two `long`s would answer differently — `unsigned int` meeting `long`, a `long` printed
after a 32-bit overflow — and where only Bitty8's widths decide — 16-bit pointers, `size_t` and
addresses — `tests_int32.sysl` holds the program to the text instead.
What that cannot see: a program the host and the emulator both get wrong the same way, and the
`long`-width cases beyond the ones written out.

The peephole pass and the emitter work on instructions and read no field: a signed `char` is
sign-extended by the generator (`LD A, #0 / CMP B, #0 / JNN / DEC A`), which `char_test` (the fold of
a zero-extended byte's test) does not match, so it fires for `unsigned char` and, by default, for
plain `char`.

## The accepted language

C99, all of it, and of C17 what § C17 lists, except what is listed below. In particular: declarators of any nesting, abstract
declarators in casts, `sizeof` and compound literals, typedef names in their scope and hidden by an
inner object, parameter or enumerator of the same name (`typedef int T; void f(void) { int T; T * x;
}` multiplies), struct, union and
enum definitions and forward declarations, bit-fields, initializer lists nested and designated
(`.f =`, `[i] =`, and chains of them), compound literals, function definitions and prototypes with
`...`, array parameters with `static` and qualifiers, every statement, every operator, the floating
types and constants (§ Floating types). One builtin is read beside C99: `__builtin_offsetof`,
which `stddef.h`'s `offsetof` is (§ The type checker).

### C17

A unit is read as C17 (ISO/IEC 9899:2018) unless `-std=` says C11 or C99 (`Target.std`). C17 is C11
with its defect reports resolved and nothing added, so `-std=c11` differs from it in
`__STDC_VERSION__` alone. What the edition changes:

| | `-std=c17` | `-std=c11` | `-std=c99` |
| --- | --- | --- | --- |
| `__STDC_VERSION__` | `201710L` | `201112L` | `199901L` |
| `__STDC_NO_ATOMICS__`, `__STDC_NO_COMPLEX__`, `__STDC_NO_THREADS__` | 1 | 1 | not defined |
| defining or undefining a conditional-feature macro of §6.10.8.3 (or `__STDC_ISO_10646__`, `__STDC_UTF_16__` …) | an error | an error | allowed |
| a typedef redefined as the same type | allowed | allowed | `redefinition of the typedef 'T'` |
| an unnamed struct or union member | an anonymous structure or union | the same | `… is not C99: give it a name` |

The three `__STDC_NO_*__` macros say what b8cc does not have yet (`__STDC_NO_THREADS__` stays while
`_Thread_local` is refused, though the library's `threads.h` is there and usable: `docs/libc.md`
§ Threads); `__STDC_NO_VLA__`, the Unicode
macros and the IEC 60559 ones are not defined. C11's seven keywords — `_Alignas`, `_Alignof`,
`_Atomic`, `_Generic`, `_Noreturn`, `_Static_assert`, `_Thread_local` — are keywords in every edition:
C99 reserves them already (§7.1.3), and clang takes them there.

- **`_Static_assert(e, "message");`** (§6.7.10) is a declaration at file scope, in a block, as the
  first clause of a `for`, and among a struct's members, where it is no member (a struct of
  assertions alone has none). `e` is an integer constant expression; when it is 0 the error is
  clang's `static assertion failed: message`, at `e`, the message's characters quoted as they are (a
  wide one's read as UTF-16). The message must be written: only C23 makes it optional. Every edition
  takes it.
- **`_Noreturn`** (§6.7.4) is a function specifier and specifies nothing else: on an object, a typedef
  or a parameter it is clang's `'_Noreturn' can only appear on functions`, and on `main` clang's
  `'main' is not allowed to be declared _Noreturn`, as `inline` is. A function any declaration of
  which says it draws clang's warnings: `function 'f' declared 'noreturn' should not return` at each
  `return`, and `function declared 'noreturn' should not return` at the closing brace when the end can
  be reached. Reaching is judged as clang's flow graph judges it: a constant condition decides a
  branch or a loop, a label, `case` or `default` can be jumped to, a `switch` without `default` can be
  passed, and a call of a `_Noreturn` function (cast to `void` or not) does not come back. The code is
  the same as without the specifier.
- **`_Alignof(type)`** (§6.5.3.4) is a `size_t` integer constant expression, of a variable-length
  array type too, whose sizes it does not evaluate. Every alignment of the target is 1, so it is 1 for
  every complete object type (an array's is its element's). Of a function type or an incomplete one
  it is an error; of an expression it is GNU's form, refused as clang's `-pedantic-errors` refuses it.
- **`_Alignas(type)` and `_Alignas(constant)`** (§6.7.5) may stand among the specifiers of an object
  or a member. `_Alignof(max_align_t)` is 1, so every alignment past 1 is extended (§6.2.8p3), which
  b8cc does not support yet: `an alignment of 2 bytes is not supported yet: every object is aligned to
  1`. 1, 0 (which specifies nothing, p6) and any complete object type are accepted and change nothing;
  a value that is not a power of two, or not an integer constant expression, is an error. On a
  typedef, a bit-field, a function, a parameter or a `register` object it is clang's error at the
  specifier; in a type name clang's warning that it is ignored. An object some declaration of which
  has one must have one on its definition (p7) — the definition with an initializer, or the last
  tentative one — clang's `'_Alignas' must be specified on definition if it is specified on any
  declaration`. As no type is aligned past 1, no specifier asks for less than its object's (p4).
- **`_Generic(e, type: e1, …, default: e0)`** (§6.5.1.1) chooses one association by the type of
  `e`, which is never evaluated, taken after lvalue conversion (C17's reading, DR 481): no qualifiers,
  an array a pointer to its first element, a function a pointer to it, a bit-field its declared type.
  A cast and a call have unqualified types already (DR 423), so `(const int)1` and a call of a
  function returning `const int` choose `int`. Plain `char`, `signed char` and `unsigned char` are
  three types, `-fsigned-char` or not; an enum is compatible with its integer type (`unsigned int`
  unless an enumerator is negative), so it chooses an association of that type and the two may not
  stand in one selection; `long double` is its own type under `-mdouble=32` too. The selection is the
  chosen expression as it is (p3): its type unconverted (`sizeof` of a chosen array is the array's),
  an lvalue or a function designator when it is one, and a constant, an address constant or a null
  pointer constant when it is one, so it serves in an array size, a `case` label, an enumerator, a
  bit-field's width, `_Static_assert` and a static initializer; a floating constant it chooses, cast
  at once, makes an integer constant expression, as clang has it. Only the chosen association is
  evaluated; every association's expression is checked. The constraints are clang's errors at the
  association's type name: two compatible types (`type 'unsigned int' in generic association
  compatible with previously specified type 'enum e'`), a type that is incomplete (`type 'void' in
  generic association incomplete`), not an object type or variably modified, and a second `default`;
  at the controlling expression, a type no association is compatible with and no `default`
  (`controlling expression type 'double' not compatible with any generic association type`), or one
  two are (`int (*)[]` with `int (*)[3]` and `int (*)[4]`). A qualified or array association type,
  which nothing can choose, draws clang's `-Wunreachable-code-generic-assoc` warning. A string
  literal a selection chooses does not initialize a character array (§6.7.9p14 asks for the literal);
  clang takes it. Every edition takes `_Generic`.
- **A typedef may be redefined** in its scope as the same type (§6.7p3): the same type however
  spelled, qualifiers included, a function's parameters compared without their own qualifiers.
  Another type is clang's `typedef redefinition with different types ('long' vs 'int')`, the new type
  first; a variably modified one is clang's `redefinition of typedef for variably-modified type`.
- **Anonymous structures and unions** (§6.7.2.1p13): a struct or union member whose specifier is an
  untagged `struct { … }` or `union { … }` and which has no declarator. It is laid out where a named
  member of its type would be (packed, starting at a byte; a union's at 0), and its members are found
  as the enclosing record's, through any depth (`TypeTables.find_member`): `.`, `->`, `offsetof`'s
  designator (with `.m` and `[i]` after it, DR 496) and an initializer's `.m` reach through it. A
  member reached through a qualified one is qualified too (`const struct { int a; };` makes `v.a`
  `const`), which clang does not do. In a union an anonymous struct's members overlap each other in
  no byte (DR 499). A name declared twice across the levels is clang's `member of anonymous struct
  redeclares 'a'` (or `union`) at the inner one, `duplicate member 'a'` at an outer one after it. A
  tagged struct (DR 492: no member, a constraint) or a typedef name with no declarator declares
  nothing: clang's warning `declaration does not declare anything`, and no member. **A flexible
  array member may end an anonymous struct**, even as its only member, when that struct ends the
  enclosing struct and the enclosing struct has another named member (WG14's answer to DR 502); clang
  refuses these as GNU extensions under `-pedantic-errors`, Bitty8 C follows the committee. An
  anonymous struct ending in one elsewhere, or in a union, is `an anonymous struct ending in a
  flexible array member must be the last member of a struct`; one that would be the enclosing
  struct's only named member is `the flexible array member 'd' is the struct's only named member`.
  In an initializer an anonymous member is a subaggregate filled in its turn, braced or with its
  braces left out (§6.7.9p20), and a `.m` reaching into it goes on, for the items after it, from the
  member after `m` (§6.7.9p17 — as `.in.x = 1, 2` goes on with `in.y`, in every edition).

C17's corrections met: DR 411 (`__STDC_VERSION__`), DR 412 (`#elif` in a group already taken), DR 423
(a cast or a call has an unqualified type), DR 481 (`_Generic`'s lvalue conversion), DR 448
(an unknown directive in a skipped group is skipped), DR 464 (`#line`), DR 466 (a `for` clause's
declarations, `_Static_assert` among them), DR 489 (`sizeof` and `_Alignof` of a non-VLA operand in an
integer constant expression), DR 413 (`.t = x, .t.l = 41` keeps the rest of `x` in `t`: implicit
initialization overrides no explicit one), DR 492, 496, 499 and 502 (anonymous members, above).
DR 483 leaves the line `__LINE__` gives inside a macro invocation spread
over lines unspecified: b8cc's is the line of the macro's name, clang's that of the closing
parenthesis. The rest of C11 is refused, each where it is written: `_Atomic` (`'_Atomic' is not
supported yet`), `_Thread_local` and `_Complex` types;
`_Imaginary` is not supported at all (Annex G is optional). Unicode literals (`u8"…"`, `u"…"`,
`U'…'`) are not read yet: `u"x"` is the identifier `u` before a string.

### Characters and constants

- **Trigraphs** (§5.2.1.1) are replaced before anything else reads the text, so `??/` at the end of
  a line splices it. Each is warned of, as clang warns: `trigraph converted to '#' character`, at
  the place it was written — but in a comment, where clang does not either. One in a group `#if 0`
  skips is warned of too (clang is silent there): the text is read whole before any directive runs.
  A place after a trigraph is its column as written.
- **Multi-character constants** (§6.4.4.4p10, implementation-defined) have clang's value: the bytes
  packed the first highest, the low `int`'s width of them kept, read as `int`. `'ab'` is 0x6162 =
  24930 and `'\0a'` 97 at either width; with a 16-bit `int` `'abc'` is 0x6263 and `'\xff\xff'` -1,
  with a 32-bit one `'abc'` is 0x616263 and `'\xff\xff'` 65535 (captured from clang for avr and
  x86-64). Plain `char`'s sign does not reach them, only a one-byte constant: `'\xff'` is -1 where
  it is signed. In `#if` the `int` is widened as plain `char` would be, as clang does (`'\xff\xff'`
  is -1 there with a signed `char` and a 16-bit `int`). Each is warned of with one of clang's two:
  `multi-character character constant`, or `character constant too long for its type` past the
  `int`'s bytes (a four-byte constant at 32 bits is warned of too, where clang keeps that warning
  off by default).
- **Universal character names** (§6.4.3): `\uXXXX` and `\UXXXXXXXX`. In a string literal the
  character is its UTF-8, as clang writes it (`"\u00E9"` is the two bytes C3 A9); in a character
  constant a character of one UTF-8 byte is that byte (`'\u0024'` is 36) and a longer one is refused
  as clang refuses it (`'\u00e9' is 2 bytes in UTF-8, too many for a character constant`). A name
  below U+00A0 but `$`, `@` and `` ` ``, a surrogate, a value past U+10FFFF and one short of its hex
  digits are errors (`the universal character name '\u0041' names 'A', which C99 §6.4.3 requires to
  be written as itself`). Decoding yields the code point before it is encoded (`read_ucn`), which a
  wide literal takes as it is.
- **Wide character constants and wide string literals** (§6.4.4.4p11, §6.4.5p5). `wchar_t` is the
  unsigned integer type 16 bits wide (`Target.wchar_type`: `unsigned int` with a 16-bit `int`,
  `unsigned short` with a 32-bit one; `abi.md` § Data types), and its encoding is UTF-16 — UCS-2 for
  every character of the Basic Multilingual Plane. `L'x'` is a `wchar_t` whose value is the code
  unit, so it promotes as `wchar_t` does: `L'\xFFFF' == -1` is true beside a 16-bit `int` and false
  beside a 32-bit one. A source character is its code point (the source is UTF-8), an escape its
  value — an octal one up to `\777`, a hex one up to `\xFFFF` (more is clang's `hex escape sequence
  out of range`) — and a universal character name its code point. A wide character constant holds
  one character: more is clang's error `wide character literals may not contain multiple
  characters`, and a character past U+FFFF (`L'😀'`, or by its universal character name) is
  `character too large for enclosing character literal type`, as clang has both with a 16-bit
  `wchar_t` (`-fshort-wchar`). `L"…"` is an array of `wchar_t`, a character past U+FFFF its UTF-16
  surrogate pair (U+1F600 is D83D DE00, as clang writes it), `sizeof L"hi"` 6; each code unit is
  stored low byte first and the terminator is a zero unit. Adjacent literals with a wide one among
  them are joined as wide (§6.4.5p4), each narrow one's characters and escapes read as a wide one's,
  so `L"a" "\x100"` holds 0x100, as clang reads it. An array whose element is `wchar_t` (qualified or
  not) is initialized by a wide string as a `char` array by a narrow one (§6.7.8p15): its length from
  the string, the terminator left out when it fits exactly, the rest zero, braced or not. A wide
  string for a `char` array, or a narrow one for a `wchar_t` array, is clang's refusal
  (`initializing the char array type 'char []' with a wide string literal`); an array of any other
  type takes neither. In `#if` a wide character constant is unsigned, as `wchar_t` is, at either
  `int` (clang's reading: `L'\xFFFF' > -1` is false); a wide string there is an error as a narrow
  one is. `b8cc -E` keeps both as written, `#` spells them with their `L`, and `L ## "x"` makes one;
  `L` alone is an identifier. The predefined `__WCHAR_TYPE__`, `__WCHAR_MAX__`,
  `__WCHAR_UNSIGNED__`, `__WCHAR_WIDTH__`, `__SIZEOF_WCHAR_T__` and their `__WINT_*__` fellows are
  clang's names (it has no `__WCHAR_MIN__`) with these types.
- **An identifier may hold universal character names and, in UTF-8, the characters Annex D lists**
  (§6.4.2.1; `annex_d.sysl`), none of Annex D's digits first. The two spellings are one identifier:
  a token's name has its universal character names in UTF-8, so `caf\u00e9` and `café` are the same
  macro and the same object, and `b8cc -E` writes `café`, as clang's does. A universal character name
  for a character Annex D does not list, or for a digit at the start, is an error (`'͸' names a
  character C99 does not allow in an identifier (Annex D)`); a UTF-8 character it does not list is a
  stray character. The symbol is the name in UTF-8, which `b8as` reads as any name: a name may hold
  any byte past ASCII (`asm.md`), as clang's ELF assembly spells it.

### Inline functions

b8cc inlines nothing, as clang at `-O0`; `inline` decides only where a function's code is (C99
§6.7.4p7). When every file-scope declaration of a function with external linkage in the unit says
`inline` and none says `extern`, its definition is an *inline definition*: it emits no code, no
symbol and none of its static objects, and every call and `&f` names the symbol `f`, which another
unit must define — or the link fails, `'f' is undefined; it is used by t.b8o`. One file-scope
declaration without `inline` or with `extern` — before the definition or after it, `extern inline`
on the definition itself — makes it the external definition, emitted `.global` as any function is;
so a header defines `inline int twice(int x) { return 2 * x; }` and the one unit that owns it adds
`extern int twice(int);`. A block-scope declaration does not count. A `static inline` function is a
static function: emitted local in each unit that defines it, used or not, as every static function
is.

The constraints of §6.7.4p3 are clang's warnings, worded as clang's: a modifiable object of static
storage duration in an inline definition, as far as the declarations before it tell, `non-constant
static local variable in inline function may be different in different files`, at its `static` (a
`const` object, an array of `const` elements among them, is not warned of); and an identifier with
internal linkage named in an inline function with external linkage, inline definition or external,
`static variable 'hidden' is used in an inline function with external linkage` (or `static function
'f'`), at the name — clang shows this one by default only from a header, and in the main file under
`-pedantic`; b8cc shows it in both. `inline` on a typedef or on a declaration declaring nothing is
`'inline' can only appear on functions`, on an object `'inline' on 'x', which is not a function`,
and on `main` `'main' is not allowed to be declared inline`.

### Old-style definitions

A definition may name its parameters in an identifier list and declare them in a declaration list
before its body (C99 §6.9.1p6), `long scale(c, f, l) signed char c; float f; long l; { … }`: any
order, `register` allowed, an array parameter a pointer and a function parameter a pointer to a
function, as in a prototype. Every such definition draws clang's warning `a function definition
without a prototype is deprecated in all versions of C and is not supported in C23`, at its name.
The declaration list's constraints are clang's errors, at clang's places: a parameter left undeclared,
`parameter 'b' was not declared, defaults to 'int'; ISO C99 and later do not support implicit int`
(an error in clang since 16, so C89's implicit `int` is refused); a name not in the list, `parameter
named 'z' is missing`; a parameter declared twice or named twice, `redefinition of parameter 'a'`; a
storage class but `register`, `invalid storage class specifier in function declarator`; `inline`,
`'inline' can only appear on functions`; an initializer, `expected ';' at end of declaration`; a
declaration with no declarator, `declaration does not declare a parameter`. An identifier list
anywhere but a definition's own declarator is `a parameter list without types is only allowed in a
function definition`; a declaration list after a prototype or `()` is `expected ';' after top level
declarator`; a list mixing names and types is `expected identifier`, `unknown type name 'T'` or `type
specifier missing, defaults to 'int'; …`.

The function has no prototype, and its type records each parameter's default argument promotion
(§6.5.2.2p6: a `char`, `short` or `_Bool` an `int` — an `unsigned short` an `unsigned int` at a 16-bit
`int` — a `float` a `double`). Each parameter arrives as that promotion (`abi.md` § Calls) and is made
its declared type on entry: a narrower integer is its low bytes already, a `_Bool` keeps the low bit
as clang truncates it (`b(2)` is 0), and a `float` is narrowed from the `double` — no code at all at
`-mdouble=32`. A call where the definition is seen converts each argument to that promotion as by
assignment, as clang does (`half(7)` passes `7.0`), promotes any argument past them, and warns of a
count other than the definition's, `too many arguments in call to 'g'` (or `too few`), at its `)` — but
not inside the definition itself, nor through a pointer or an earlier `()` declaration, which promote
every argument.

A prototype after the definition must have as many parameters, no `...`, and each compatible with the
promotion (§6.7.5.3p15), or the types conflict; one with parameters draws clang's warning `a function
declaration without a prototype is deprecated in all versions of C and is not supported in C23`, at the
definition. A prototype before it with as many parameters gives the function its type, its `...`
too, when each parameter of it is compatible with the promotion, or failing that with the declared
type — clang's GNU extension, warned of at the parameter, `promoted type 'int' of K&R function
parameter is not compatible with the parameter type 'char' declared in a previous prototype`; the
parameter then travels as the prototype says. Otherwise the types conflict. A prototype after a `()`
declaration must likewise name promotions: `int f(); int f(float);` conflicts.

Not given: clang's other `-Wdeprecated-non-prototype` warnings — on a `()` declaration a definition
or prototype follows, and on a call passing arguments to a function without a prototype — which do not
concern old-style definitions alone; and clang's notes, as b8cc gives none.

### Declarations that declare nothing

A declaration must declare a declarator, a tag or an enumeration's constants (§6.7p2). One that does
not is clang's warning at its start, at file scope, in a block or as a member: `int;`, `static int;`,
`T;` of a typedef name, an untagged `struct { int a; };`, a member `int;` or `struct Q;` —
`declaration does not declare anything` (a member that is an untagged enumeration's constants
excepted, as clang). A `typedef` with no declarator, whatever it also declares, is `typedef requires a
name`. On a declaration of a tag or of enumeration constants alone, a storage class or a `const` or
`volatile` is ignored: `'static' ignored on this declaration`, at the word, the storage class first.

### Variable-length arrays

An array whose size is not an integer constant expression is a variable-length array (C99
§6.7.5.2p4): `short a[n]`, `char m[r][c]`, `short d[r][3]`, `short b[3][c]`, a size of any integer
type (a `long` or `long long` one is taken modulo 2¹⁶, as every address is). Each size is evaluated
once, where its declarator is reached, the sizes of one declarator in the order they are written (as
clang orders them); a typedef's sizes at the typedef (§6.7.7p3), so `typedef char T[n]; n += 10; T
x;` gives `x` the size `n` had. A pointer to one, `short (*p)[c]`, is indexed, stepped by `++`, `--`,
`+=` and `-=`, and subtracted by the array type's size as the program runs. `sizeof` of a
variable-length array type is computed as the program runs and is not a constant; its operand is
evaluated then, `sizeof a[n++]` and `sizeof *q++` included, and one of any other type, even a
pointer to such an array, is not (§6.5.3.4p2). A cast to a pointer to one evaluates the cast's sizes.

A parameter `short m[r][c]` is adjusted to `short (*)[c]` as any array parameter is, and the sizes
its type keeps are evaluated on entry, after every parameter has arrived; the outermost size, which
the adjustment drops, is not evaluated (clang evaluates it, for its effects). A prototype may write
an unspecified size as `[*]` (§6.7.5.2p4), `int sum2(int, int, short [*][*])`, and a size naming an
earlier parameter, `int rows(int n, short (*)[n])`: a variable-length array type is compatible with
an array of any size. The frame and the storage are `abi.md` § Stack and frames: a function that
makes one addresses its frame from Y, and each array is given back where its scope ends — at the end
of its block and by every `break`, `continue`, `goto` and `return` that leaves it — so one declared
in a loop's body takes the same storage on every pass. A size that is zero or negative as the program
runs is undefined behaviour, as in C, with no diagnostic, and so is one too large for the room between
the stack and the heap: nothing checks it.

The constraints are clang's texts, at clang's places:

| Construct | Diagnostic |
| --- | --- |
| at file scope, an object or a typedef (`int g[n];`) | `variable length array declaration not allowed at file scope`; a pointer to one: `variably modified type declaration not allowed at file scope` |
| `static int a[m];` in a block (a `static` pointer to one is allowed) | `variable length array declaration cannot have 'static' storage duration` |
| `extern char b[2][m];` in a block | `variable length array declaration cannot have 'extern' linkage`; a pointer to one: `variably modified type declaration cannot have 'extern' linkage` |
| an initializer, at the first size | `variable-sized object may not be initialized` |
| a member of a struct or union | `fields must have a constant size: 'variable length array in structure' extension will never be supported` |
| a compound literal `(int[m]){1}` | `compound literal cannot be of variable-length array type` |
| a `goto` into the scope of an identifier of variably modified type — an array, a typedef or a pointer — forward or back (§6.8.6.1p1) | `cannot jump from this goto statement to its label`, at the `goto` |
| a `case` or `default` label in such a scope the `switch` is outside (§6.8.4.2p2) | `cannot jump from switch statement to this case label`, at the label |
| `[*]` outside a prototype's parameters | `star modifier used outside of function prototype`, at the `[` |
| `[*]` in a definition's parameter | `variable length array must be bound in function definition`, at the parameter |

A size that is an arithmetic constant but not an integer constant expression, `int k[(int)(1.5 +
1.0)]`, is taken as its value when that is greater than zero, as clang folds it, with clang's
`variable length array folded to constant array as an extension` at file scope; one that is not, such
as `(int)-1.5` or `1 / 0`, makes a variable-length array. clang gives its notes (`jump bypasses
initialization of variable length array`) and b8cc does not; where a `switch` has two labels in such
a scope, b8cc reports them in the order written and clang the last first; after `[*]` outside a
prototype b8cc says nothing more of the declaration, where clang may add that it needs a size; and a
block-scope array of a folded size is a constant array to b8cc, so its `sizeof` is a constant, where
clang makes it a variable-length array.

### Translation limits

C99 §5.2.4.1 asks for a 4095-character logical line and 63 levels of parentheses; the compiler goes
well past both. **A chain of operators costs the compiler no host stack in proportion to its
length**: the type checker and the code generator walk binary operators (every one, `&&`, `||` and
the comma among them), assignments, conditionals and the prefix operators `* ! - + ~` with a stack of
their own rather than by recursion, in the order recursion would take, so the code is what it was
for a short chain, instruction for instruction. Where the parser and the walks that are still
recursive stop, measured on the host's 8 MB main stack (`-O0 -S`):

| chain | before | now |
|---|---|---|
| `s = 0 + v + v + …`, and any operator, comparison, `&&`, `||` or comma chained to the left, at any operand type | 374 to 421 terms (188 of a pointer) | none met: 100000 terms of `+` or `<`, 20000 of `&&` or `,` |
| a static initializer's constant chain, and its address chain (`gbuf + 1 - 1 + …`) | 421, and 400 to 600 | none met: 100000, and 2000 |
| a parenthesised operand inside the next, `(v + (v + (…)))` | 421 levels | 2515 levels |
| `a = b = c = …` | 514 | 5039 |
| `x ? a : y ? b : …` | 746 | 5039 |
| prefix operators, `- ~ - ~ … v` | 560 | 5000 |
| casts, `(int)(int)… v` | 768 | 1250 |
| `*&*&… v` | — | 500 |

The parenthesised, assignment, conditional and prefix chains end in the parser's recursion, which
reads a nested operand by descending into it; a cast and `&` are still checked by recursion. A long
chain at `-O1` takes the peephole pass time in proportion to its rewrites times the function's
length (a chain of 20000 `&&` terms some 60 s; 2000 under a second).

## The type checker

Types are those of `docs/abi.md`, as the target description gives them (§ The target): `char` 8
bits and unsigned unless `-fsigned-char`, `signed char` and `unsigned char`,
`_Bool` a byte, `short` and `int` 16 bits, `long` and `unsigned long` 32 (in every spelling: `long
int`, `signed long`, `long unsigned int`…), `long long` and `unsigned long long` 64 (`long long int`,
`signed long long`, `long int long`…), `float` IEEE binary32 and `double` and `long double` binary64,
pointers 16, every alignment 1. The tests hold every type,
value and layout to clang with `--target=msp430 -funsigned-char` (which has these widths), layouts
under `#pragma pack(1)` (which has this alignment), and plain `char` both ways to host clang's output
with `-fsigned-char` and `-funsigned-char`, captured once. A plain `char` bit-field is signed exactly when plain `char`
is, as with clang.

- **Scopes**: file, block, function body (with its parameters) and prototype scopes, for ordinary
  identifiers and for tags apart; members per record, labels per function. A redeclaration in one
  scope is an error unless both declarations have linkage, and then the types must be compatible and
  the name takes their composite (`extern int a[]; int a[3];`). `static` after a non-`static`
  declaration and the reverse are errors; a block-scope `extern` meets the file-scope declaration.
  A typedef may not be repeated (C99, not C11).
- **Conversions**: the integer promotions at 16-bit `int` — `unsigned char + unsigned char` is
  `int`, but `unsigned short` promotes to `unsigned int`, and `long`, `long long` and their unsigned
  types stay as they are. A bit-field promotes by its width, whatever its declared type, as clang has it: narrower
  than 16 bits, or 16 and signed, to `int`, 16 and unsigned to `unsigned int`, and only a wider
  one — a `long` — as its type; an assignment to one, a prefix `++` or `--` of one and a comma ending
  in one promote the same way, a postfix `++` or `--` by its declared type. A bit-field of a signed
  type, plain `int` among them, holds a signed value; the usual arithmetic conversions (`int +
  unsigned` is `unsigned`; `unsigned + long` is `long`, which holds every `unsigned int`; only
  `unsigned long` makes a `long` operation unsigned; a `long long` holds every value of every
  narrower type, `unsigned long` among them, so only `unsigned long long` makes a `long long`
  operation unsigned, at either width of `int`). Above every integer type the floating ones:
  `long double` meeting anything is `long double`, then `double`, then `float`, and an integer
  meeting a floating type converts to it; `float` meeting `float` or an integer stays `float`, and
  `float` is never promoted but as a variadic argument or one passed without a prototype (§ Floating
  types). An enum's compatible type is `unsigned int`
  when no enumerator is negative and `int` otherwise, as clang chooses; the enumerators are `int`.
- **Integer constants** take the first type of C99 §6.4.4.1p5's list that holds the value: unsuffixed,
  a decimal one is `int`, `long`, `long long` (`32768` is a `long`, `2147483648` a `long long`), and
  an octal or hexadecimal one `int`, `unsigned int`, `long`, `unsigned long`, `long long`, `unsigned
  long long` (`0x8000` is `unsigned int`, `0x10000` `long`, `0x80000000` `unsigned long`,
  `0x100000000` `long long`, `0x8000000000000000` `unsigned long long`); `u` keeps the unsigned types
  of the list, `l` starts it at `long` and `ll` at `long long`, in either case and either order with
  `u`. A decimal constant without `u` past `LLONG_MAX` has no type and is refused, and so is any
  constant past 64 bits (§ What is refused). Constants fold in 64 bits, an unsigned `long long` as
  unsigned (its division, remainder, right shift and orderings).
- **Expressions**: lvalues and modifiable lvalues (no `const`, no array, no struct with a `const`
  member), array and function decay, pointer arithmetic and comparison, assignment compatibility as
  §6.5.16.1 says it (no implicit integer–pointer conversion, no dropped qualifiers, `char`, `signed
  char` and `unsigned char` three types), casts between scalars but between a pointer and a floating
  type (§6.5.4p4: `operand of type 'double' cannot be cast to a pointer type`, `pointer cannot be cast
  to type 'float'`, clang's words), `sizeof`, `?:`, the comma. `%`, the shifts, `~` and the bitwise
  operators and their assignments take integers only; `[ ]` an integer index; `switch` an integer
  value. A call
  through a prototype is checked against it; a variadic one checks its named arguments and promotes
  the rest. There are no implicit declarations; a declaration with no prototype, `int f();`, is
  incompatible with a variadic one, so a variadic function is called only through its prototype.
- **Integer constant expressions** are folded in the type each operator computes in, wrapped to
  its width after every step (`65535u + 1` is `0`, `32767 + 1` is `-32768`, `-1 < 1u` is `0`,
  `65535u + 1L` is `65536`, `0xFFFFFFFFul + 1` is `0`, `-1L < 1u` is `1`, `(int)70000L` is `4464`). They
  size arrays and bit-fields, give enumerators their values (which must fit `int`), label cases
  (duplicates are compared after conversion to the switch's promoted type), and check static
  initializers, which must be arithmetic constants, null pointers or address constants (`&x`, an
  array, a function, a string, plus or minus a constant). As §6.6p6 says, an integer constant
  expression holds a floating constant only as the immediate operand of a cast: `int a[(int)2.5]` is
  two elements, while `(int)(1.5 + 1.0)`, `(int)-1.5` (whose operand is a unary minus, not a
  constant) and `1.0 < 2.0` are arithmetic constants a static initializer may hold but an array's
  size, a case label, an enumerator or a bit-field's width may not.
- **`__builtin_offsetof(type, member-designator)`**, spelled as clang and gcc spell it and behind
  `stddef.h`'s `offsetof`, is an integer constant expression of type `size_t` (C99 §7.17p3): the
  byte offset of the designated member, where the designator is a member name followed by any
  `.member` and `[index]` (`arr[2].y[1]`). Every member of a union is at 0. A subscript must be an
  integer constant expression, since §7.17 asks that `&(t.member-designator)` be an address
  constant; like clang's, it may lie outside its array (`arr[-1]`). The type must be a complete
  struct or union, each `.member` must name a member of a struct or union, each `[index]` must
  follow an array, and the designated member may not be a bit-field — each an error, as in clang.
- **Variadic functions** (C99 §7.15). A definition may end its parameters with `, ...` after at least
  one named one. `stdarg.h`'s `va_list` is `char *`, and its macros are four builtins spelled as clang
  spells them. `__builtin_va_start(ap, last)` needs a variadic function, and `last` must name its last
  named parameter; `__builtin_va_arg(ap, type)` takes any complete object type but an array and is not
  an lvalue; `__builtin_va_end(ap)` and `__builtin_va_copy(dest, src)` are `void`. Each `ap` (and
  `dest`) must be a modifiable lvalue of type `char *` — clang's builtins take theirs by reference
  too — and `src` a `char *` value, so a `va_list` may be passed down and used through a pointer. A
  type the default argument promotions change (`float`, `char`, `short`, `_Bool`, and `unsigned short`
  where `int` is 16 bits) is accepted by `va_arg` with clang's `-Wvarargs` **warning**, in its words:
  `second argument to 'va_arg' is of promotable type 'float'; this va_arg has undefined behavior
  because arguments will be promoted to 'double'`, the promotion named as the target has it (`unsigned
  int` for `unsigned short` beside a 16-bit `int`). It is placed at the type name's first token, where
  clang places a qualified type's at its specifier (`const float`'s at `float`). The generator reads
  the promotion (§ Code generation). Each misuse is an error
  naming the builtin, e.g. `'va_start' used in a function that is not variadic`, `the second argument
  of 'va_start' must be 'b', the last named parameter`, `the second argument of 'va_arg' must be a
  complete object type, not 'void'`, `the first argument of 'va_arg' must be a modifiable 'va_list' (a
  'char *'), not 'int *'`, `'va_end' takes 1 argument, not 2`; the cases clang only warns about under
  `-Wvarargs` (a `va_start` naming another parameter, a `va_arg` of an array type) are errors here.
- **Initializers**: designators (`.f`, `[i]`, chains), brace elision, a string for a `char` array
  (whose NUL may be left out when the array is exactly as long), array sizes from the initializer,
  and excess elements refused. The items after a designated one go on from the subobject after the
  one it reached, at that depth, before rising (§6.7.9p17: `{ .in.x = 1, 2, 3 }` gives `in.y` 2 and
  the member after `in` 3; `{ [0][1] = 1, 2, 3 }` gives `[0][2]` 2 and `[1][0]` 3); a designated
  aggregate whose initializer is not braced takes its items with its braces left out (`.in = 1, 2`).
- **Layout**: members in order with no padding. Bit-fields take the bits after the last one and may
  cross bytes; a zero-width bit-field moves to the next multiple of its type's size, and a member
  that is not a bit-field starts at the next byte — what clang does under `#pragma pack(1)`. A
  flexible array member adds nothing to the size.
- **Statements**: conditions are scalars, a `switch` value an integer; `break`, `continue`, `case`
  and `default` only where they belong; no duplicate case value, default or label; every `goto`'s
  label defined in its function; `return` checked against the function's type.

## Code generation

There is no intermediate form: code is written straight from the typed tree, one function at a time,
as `isa` instruction values (`emit.sysl`) — each with the symbol the linker finishes beside it, where
it has one — labels and branches. The peephole pass then rewrites the function, and its branches are
relaxed and it is written out with `isa.format`.

- **Values.** Every expression leaves its value in D (A high). A value of a one-byte type is held
  extended to all of D — sign-extended for `signed char`, zero-extended for `char`, `unsigned char`
  and `_Bool` — so arithmetic is always 16-bit and only a store or a conversion to a narrower type
  looks at the width; conversion to `_Bool` makes 0 or 1. An expression of struct, union, array or
  function type leaves its address.
- **`long`.** A `long` or `unsigned long` is left in X:D — the high word in X, the low in D — where a
  function returns one, so a call's result needs no move and a conversion to a narrower type finds
  the low word in D already. A narrower value widens by its own signedness (`LD X, #0`, then `DEC X`
  behind `JNN` for a negative signed one); a pointer is zero-extended, and a `long` becomes a pointer
  by its low word. X:D is never held across another subexpression's code: an operand is pushed, X
  then D, so its four bytes lie as an argument's do. `+`, `-`, `&`, `|` and `^` walk the two pushed
  operands a byte at a time (`LD B` / `ADC B` / `ST`, the loads and stores keeping the carry); `*`,
  `/`, `%` and a shift by a variable call `__mul32`, `__div32`, `__udiv32`, `__mod32`, `__umod32`,
  `__shl32`, `__sar32` or `__shr32` (`runtime.md`), whose arguments are the pushed operands; a shift by
  a constant 16 to 31 is a move of words and a 16-bit shift. Unary `-` subtracts from zero a byte at
  a time, `~` complements both words. Equality ORs the XOR of each pair of bytes; an ordering
  subtracts byte by byte (`SUB`, then `SBC`) and reads C or N and V, `>` and `<=` subtracting the left
  operand from the right, since the loads between the bytes would spoil Z. A `long`'s truth ORs all
  four bytes. A `switch` on one keeps it in the frame and compares each case's low word, then its
  high one.
- **`long long`** (`gen_llong.sysl`). A `long long` or `unsigned long long` is left **on the stack**:
  the code that makes one pushes its eight bytes, the highest word first so they lie little-endian as
  an argument's do, and the generator counts them like any temporary; four words do not fit the
  registers. So an argument is already in place where it is made, and every use pops or drops it: a
  store copies the top eight bytes to the object and keeps them (an assignment's value), a statement
  drops them, a conversion to a narrower type pops the low word into D (and the next into X for a
  32-bit type), and a narrower value converts to one by widening into X:D as for `long` and storing
  X:D and two words of its sign (or of zeros) under a reservation of eight bytes. A binary operation
  pushes the left operand, then the right; `+`, `-`, `&`, `|` and `^` walk the bytes (`LD B` / `ADC B`
  / `ST` into the left operand) and drop the right; `*`, `/`, `%` and every shift call `__mul64`,
  `__div64`, `__udiv64`, `__mod64`, `__umod64`, `__shl64`, `__shr64` or `__sar64` (`runtime.md`), which
  leave the result over the left operand, a shift's count being pushed as one word. Unary `-`
  subtracts from zero a byte at a time and `~` complements each word, in place. Equality ORs the XOR
  of the bytes and an ordering subtracts byte by byte, as for `long`; a truth value ORs the eight
  bytes and drops them. `++` and `--` add ±1 a byte at a time to a copy. A `switch` on one keeps it in
  the frame and compares each case word by word from the low one. A `long long` index or pointer
  offset uses its low word, which is all a 16-bit address takes.
- **`float`, `double` and `long double`** (`gen_float.sysl`). A `float` is held where a `long` is, in
  X:D (the sign and exponent in X), and a `double` or `long double` where a `long long` is, on the
  top of the stack; each is loaded, stored, passed, returned, dropped and copied by the same code as
  the integer type of its size. Only the operations differ, and each calls a soft-float helper
  (`abi.md` § Runtime helpers): a binary `+`, `-`, `*` or `/` pushes the left operand, then the right
  (a `float` from X:D, a `double` already pushed), and calls `__addsf3` … `__divdf3`; a comparison
  calls `__cmpsf2` or `__cmpdf2` and tests B or A as `abi.md` § Comparisons tabulates; `++` and `--`
  add or subtract 1.0 through the same helpers; a compound assignment computes in the usual
  arithmetic conversions of the target's type and the value's, so `i += 0.5` for an `int i` converts
  `i` to `double`, adds, and converts back. Unary `-` flips the sign bit in place (`XOR A, #0x80` on
  X's high byte, or on the top byte of the pushed `double`), with no helper, and unary `+` is nothing.
  A floating value's truth ORs its bytes with the sign bit masked, so `-0.0` is false and a NaN true.
  A floating constant is loaded as its bits (`LD X` / `LD D`, or four pushed words), and a constant
  condition is decided while generating.
- **Floating conversions.** `float` to `double` reserves an 8-byte slot, stores X:D in its low half
  and calls `__extendsfdf2` there; `double` to `float` calls `__truncdfsf2`, which answers in X:D. An
  integer of 32 bits or fewer is widened to X:D first (by its signedness; a type narrower than 32
  bits then fits a signed `long`), and pushed for `__floatsisf` or `__floatunsisf`, or stored in an
  8-byte slot for `__floatsidf` or `__floatunsidf`; a 64-bit one is converted where it lies by
  `__floatdisf`, `__floatundisf`, `__floatdidf` or `__floatundidf`. To an integer: a 64-bit type takes
  `__fix{,uns}{sf,df}di` (a `float` first stored in an 8-byte slot), a 32-bit one `__fix{,uns}{sf,df}si`,
  and a narrower one `__fixsfsi` or `__fixdfsi` and then its low bits, as a `long` narrows; `_Bool` is
  the test against zero, no helper. A value out of the integer type's range — undefined in C —
  saturates at the 32- or 64-bit conversion's limits (a NaN gives 0) and a narrower type keeps the
  low bits of that, so `(int16_t)1e6` is 16960 and `(int32_t)1e10` is 2147483647 (§ Floating types).
- **Bit-fields** (`gen_bits.sysl`). A bit-field's value is held as its promotion is: in D, extended
  from its width (sign-extended when its declared type is signed), or in X:D for a `long` one wider
  than 16 bits. A read within one or two bytes loads the byte or word and shifts and masks it in D;
  any other read builds the value a byte at a time in a temporary on the stack, each byte shifted out
  of the pair of bytes it straddles. A store reads and rewrites each byte the bit-field reaches once,
  in order, keeping the bits outside it (a byte it fills whole is only written), and leaves the value
  the bit-field then holds — what an assignment, a compound assignment and a prefix `++` or `--`
  answer; a postfix one answers the value before, of the declared type. A compound assignment
  computes in the usual arithmetic conversions of the bit-field's promotion and the value's type.
  With the peephole pass, a read within a byte takes 4 bytes more than reading an ordinary member
  and a store of a constant into one byte 14 more (`gen_bit_field_access_sizes`).
- **The frame.** A function reserves one frame for every local of every block (sibling blocks share
  space) and every temporary object, with `ADD SP, #-n`; there is no frame pointer. A temporary is
  pushed, and the generator counts the bytes pushed, so a local or parameter is `[SP+o]`, an offset
  from SP read unsigned to 255 (`bitty8.md` §4); past 255 bytes it is reached through X (`MOV X, SP`
  / `ADD X, #o`). The address of a local is `LEA X, [SP+o]`. A one-byte integer in the frame whose
  `++` or `--` is a statement of its own is stepped in place, `INC`/`DEC [SP+o]`. An operand or an
  argument loaded from memory only to be pushed is pushed from there, `PUSH M`, and `0` is `CLR D`.
  Parameters are above the return
  address, the hidden struct-result pointer first. Because a parameter's offset depends on the size
  of the frame, each function is generated twice and the first walk only measures it.
- **Registers.** X is scratch and never live across a subexpression's code: an address that must
  survive one is pushed. Y, callee-saved, is used only to copy a struct, saved around the copy.
- **Operators.** `+`, `-` and unary `-` are the 16-bit operations on D (`ADD D`, `SUB D`, `NEG D`,
  `bitty8.md` §5); `&`, `|`, `^` and `~` stay byte pairs, the machine having no logic on D. A
  constant right operand is folded into the instruction: `ADD D, #k`,
  byte-wise `AND`/`OR`/`XOR` that skip a byte the constant leaves alone, shifts by a constant as
  `SHL D` (or `SHR D`, `SAR D`) per bit after a byte move for 8 or more, multiplication by any
  constant as shifts and adds (§ Multiplication by a constant), and division and remainder by any
  constant but 0 inline (§ Division by a constant). Everything else — `*` by a variable, `/` and
  `%` by a variable or by 0, a signed `/` or `%` by −32768, a shift by a variable — calls the
  helper of `runtime.md` with the left operand in D and the right in X. Pointer arithmetic scales
  by the pointee's size, the inline multiplication (a variable-length array's size alone calls
  `__mul16`), and a pointer difference divides by it (an arithmetic shift for a power of two, the
  exact quotient needing no rounding, and the inline division otherwise).
- **Comparisons** are `CMP D, [SP+o]` against a pushed operand, or `CMP D, #k` against a constant k
  as `abi.md` § Comparisons says: unsigned `>` and `<=` compare with k + 1, and the bounds that make
  the answer fixed (`u < 0`, `s >= -32768`) need no compare at all. A compare against 0 still sets
  the flags from D — `OR B, A` for equality and an unsigned `>` or `<=`, `OR A, #0` for a signed `<`
  and `>=`, `CMP D, #0` for a signed `>` and `<=` — since the code that left the value (a call, a
  postfix `--`) may have left them from something else. A `switch` compares D with each case by `CMP
  D, #k`, a word at a time for a wider type. A condition branches; `&&`, `||` and `!` are branches
  too, and a truth value is made 1 or 0 only where it is used as a value.
- **32 and 64 bits.** A `long` sum or difference pops each word of the left operand into D and adds
  the right's with `ADD D` then `ADC D` (`SUB D`, `SBC D`), the pops and stores between leaving the
  carry; a `long long`'s is the same chain over four words. A `long` constant is added by `ADD D, #lo`,
  `INC X` on the carry and `ADD X, #hi`; negation is `NEG D` then zero minus the high word with the
  borrow. Equality pops the right's words and compares, `CMP D` then `SBC D`, Z sticky over all of
  them; an ordering subtracts a word at a time and reads no Z. Widening a signed value to 32 bits is
  `EXT X`.
- **Branches** are kept apart from the other instructions, whose lengths are known as they are
  written. A branch whose target is beyond a relative branch's −128…127 becomes `JMP` (behind the
  inverse condition when it is conditional), repeated until every one reaches.
- **Calls** follow `abi.md`: arguments right to left, converted to the parameter's type (or promoted
  where there is no prototype or they are variadic, a `float` to `double`), each a word, a `long`'s or
  a `float`'s four bytes, a `long long`'s or a `double`'s eight, or a struct copied and rounded up to
  an even size; the caller removes them, by `ADD SP` rather than `POP X` where the result is a `long`
  or a `float`. A struct result goes to a frame temporary whose address is the hidden first argument.
  A `long long` or `double` result goes to eight bytes the caller reserves on the stack before the
  arguments, whose address is the hidden first argument, so once the arguments are removed the
  result is on the top. A call through a pointer is `CALL X`.
- **`stdarg.h`.** The variadic arguments lie above the named ones, the first just past the last
  named parameter's slot, so `va_start` stores that frame address in `ap` and `va_copy` copies a
  pointer. `va_arg(ap, t)` moves `ap` on by the size of `t`'s promotion rounded up to an even one and
  reads a `t` where `ap` was — a type narrower than `int` is the low bytes of its promotion's slot, a
  `double` its eight bytes, a `float` the `double` it was passed as, read from all eight bytes and
  converted, and a struct is left where it lies, its address the value. `va_end` only evaluates `ap`.
- **`switch`** is a chain of compares of the promoted value with each case, then a jump to `default`
  or past the end.
- **Data.** An object with static storage is written from its initializer — flattened the way the
  type checker reads it, with brace elision and designators, later items overriding earlier ones (a
  union's designated member drops what another of its members was given, §6.7.8p17), a
  bit-field's value cut to its width into its bits, a floating value as its bits once converted to
  the object's type as the checker folded it — into `.data`, `.rodata` when every byte is
  `const`, or `.bss` when it is all zeros; an address constant is a `.word` the linker finishes, and
  is refused for a bit-field. String literals are in `.rodata`. A local's initializer zeroes the
  bytes it does not name, a bit-field's among them, and stores the rest. A file-scope object defined with no
  initializer is in `.bss`.
- **Symbols.** C names are the assembly names (`abi.md` § Symbols), exported with `.global` unless
  `static`; a `static` local is `__<function>_<name>_<n>`, a string `__str<n>`, a label of the
  function `.L<n>` and a C label `.U_<name>`. A C name the assembler would read as a register — `a`,
  `b`, `d`, `x`, `y`, `sp`, `f` in either case — is written in parentheses, `[(x)]`, `CALL (f)`.
- **`main`** reaching its `}` returns 0 (C99 §5.1.2.2.3).

### Division by a constant

A 16-bit `/` or `%` by a constant is written inline (`gen_div.sysl`), at `-O0` as at `-O1`: `-O`
selects only the peephole pass, which then drops a push or a sign test the code around already made.
The machine has no multiply, and the helpers take a step per bit of the dividend, so the rule was
measured rather than borrowed: every inline form below runs fewer instructions than the helper's call
at every dividend from the divisor up, and loses only below it, where the helper answers in a step or
two (`100 % 1000`: 43 instructions inline, 21 through `__umod16`).

- **A power of two, 2^k.** Unsigned: `/` is the shift right, `%` the `AND` with 2^k − 1 (a byte the
  mask leaves alone is skipped). Signed: `/` biases a negative dividend by 2^k − 1 (`OR A, #0`,
  `JNN`, `ADD D, #2^k−1`) and shifts arithmetically, so the quotient rounds toward zero; `%` masks a
  non-negative dividend, and a negative one's magnitude negated back (`NEG D`, mask, `NEG D`), so the
  remainder takes the dividend's sign. A divisor of −2^k negates the quotient; ±1 answers the
  dividend, its negation or 0.
- **An unsigned divisor above 32768.** The quotient is 0 or 1: `/` is `CMP D, #c`, `CLR D`, `ROL D`,
  `XOR B, #1`; `%` subtracts c when `CMP D, #c` leaves C clear.
- **Any other divisor** multiplies by a reciprocal (Granlund and Montgomery, 1994): floor(x / c) =
  floor(x · m / 2^n) for a magic number m of at most 17 bits. The generator tries n from 16 up with
  m = ⌈2^n / c⌉, keeps each pair for which the identity holds over the whole range of dividends —
  checked at every x = kc − 1 and at the top, the only dividends a product that can only answer high
  gets wrong — and takes the one that writes the fewest instructions, then the fewest bytes. The high
  half of x · m is accumulated a bit of m at a time from its lowest one, x pushed: `ADD D, [SP+0]`
  then `ROR D` for a one, the carry out of the 17-bit sum rotated back in, and `SHR D` for a zero. The
  bits that leave D are only ever the product's discarded low half, so nothing beyond D is kept. What
  n leaves over is a shift right (a byte move for 8 or more). `%` then computes x + q · (2^16 − c),
  q pushed and multiplied by the constant 2^16 − c as § Multiplication by a constant writes it —
  most often q · c and a `NEG D`, and x × 1000's three digits (1024 + 8 − 32) in place of its six
  ones. A signed dividend is divided by
  its magnitude, 0 to 32768 (so −32768 needs nothing of its own), the magic number chosen for that
  range; the quotient is negated when the dividend was negative (`LD X, [SP+o]` sets N from the saved
  dividend without touching D), or when it was not and the divisor is negative, and the remainder
  when the dividend was negative. A signed divisor of −32768 has no 16-bit magnitude and keeps the
  helper, and division by 0 keeps the helper's answer to it.

Instructions executed inline and through the helper (`gen_div_costs_against_the_helper`, with the
pass), at a dividend of 100 and at 60000 (unsigned) or −30000 (signed):

| operation | inline | helper | operation | inline | helper |
| --- | --- | --- | --- | --- | --- |
| unsigned `/ 10` | 29, 29 | 76, 145 | signed `/ 10` | 33, 35 | 94, 165 |
| unsigned `% 10` | 37, 37 | 79, 148 | signed `% 10` | 41, 43 | 97, 168 |
| unsigned `/ 7` | 27, 27 | 78, 147 | signed `/ 24` | 32, 34 | 92, 161 |
| unsigned `% 1000` | 43, 43 | 21, 125 | signed `% 24` | 41, 43 | 95, 164 |
| unsigned `/ 40000` | 4, 4 | 18, 116 | signed `% 1000` | 47, 49 | 39, 148 |
| unsigned `% 40000` | 2, 3 | 21, 119 | signed `/ -7` | 30, 30 | 98, 165 |
| | | | signed `/ 2` | 2, 3 | 96, 165 |
| | | | signed `% 32` | 3, 6 | 97, 166 |
| | | | signed `/ 64` | 7, 8 | 92, 161 |

Over every divisor from 3 to 65535 that is not a power of two, the high half writes 12 to 40
instructions in 14 to 56 bytes (11 to 37 in 13 to 52 for a signed dividend, before the sign's 8 or
so), and a remainder adds its multiplication's at most 22. The price is bytes: an unsigned quotient by 10 takes
37 where the call took 6, a remainder by 10 47. Built with it, `libc.b8a`'s `.text` grows by 1149 bytes (146537 to 147686) in the
members whose C divides by a constant — the calendar (`__yalibc_tm`, `mktime`, `strftime`, `wcsftime`),
`cbrt`, `cbrtf`, `__yalibc_format_float`, the temporary names and `__yalibc_assert`'s line number; a
program writing an `int` with `printf` links what it did, `__format` dividing by a variable base. A
`long` or `long long` `/` or `%` by a constant still calls its helper: across the benchmark programs
those calls are under half a percent of the instructions executed.

### Multiplication by a constant

A 16-bit `*` by a constant is written inline (`gen_div.sysl`), at `-O0` as at `-O1`, and so is
every scaling by a constant size: an index or pointer step over an element of 5 or 14 bytes, a
compound `*=`, a bit-field's. Signed and unsigned operands give the same low 16 bits, so one form
serves both. The product of x and the word w is built in D from w's digits, highest first, x pushed:
a shift left to the next nonzero digit (a `SHL D` per bit, or from 8 on a byte move and `SHL A`),
then `ADD D, [SP+0]` for a digit 1 or `SUB D, [SP+0]` for a −1, and w's trailing zeros as one shift.
The digits are tried four ways — w's binary ones, its non-adjacent form (no two nonzero digits side
by side: 15 is 16 − 1, 1000 is 1024 + 8 − 32), and both of 2^16 − w with a `NEG D` after (−3 is
x · 3 negated) — and the one that writes the fewest instructions, then the fewest bytes, is taken.
A single digit is a shift and no push: a power of two, and with the negation −1 (`NEG D` alone) or
−16. 0 loads 0, 1 writes nothing. The peephole pass reads x from where it lay rather than pushing it
again where x was itself a word on the stack.

**The rule against `__mul16`:** the call is kept only when the inline form would run more
instructions in more bytes than the call's least, 58 instructions (`LD X, #w`, `CALL` and the
helper's 56 for a byte-wide multiplier, `runtime.md` § 16-bit multiply) in 6 bytes. No 16-bit
constant meets it: over every w from 1 to 65535 the dearest form runs 24 instructions in 31 bytes
(`gen_mul_plans_over_every_constant`), so every constant multiplication is inline; `__mul16` is
called only for a variable operand and a variable-length array's size.

Instructions executed inline and through the helper (`gen_mul_costs_against_the_helper`, with the
pass), unsigned, at 100 and 60000 (the inline cost is the same at both):

| `x *` | inline | helper | form | `x *` | inline | helper | form |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 3 | 4 | 58, 58 | 2 + 1 | 255 | 5 | 64, 64 | 256 − 1 |
| 5 | 5 | 58, 58 | 4 + 1 | 1000 | 14 | 65, 107 | 1024 + 8 − 32 |
| 7 | 6 | 59, 59 | 8 − 1 | 32767 | 12 | 65, 116 | 32768 − 1 |
| 10 | 6 | 58, 58 | 8 + 2 | 0xFFFF | 1 | 65, 117 | −1 |
| 15 | 7 | 60, 60 | 16 − 1 | 0xFFFD | 5 | 65, 116 | −(2 + 1) |
| 24 | 7 | 58, 58 | 16 + 8 | 0x5555 | 23 | 65, 109 | binary |
| 100 | 10 | 59, 59 | 64 + 32 + 4 | | | | |

Across the benchmark programs the calls of `__mul16` fall from 4558 to 266 (the rest by a
variable) and the instructions executed in it from 254355 to 14812: `words.c` 479852 to 387440,
`calc.c` 255469 to 227909, `game.c` 4612033 to 4519393. The price is bytes where a constant has many
digits: `libc.b8a`'s `.text` grows by 29 bytes (147686 to 147715; 157337 to 157376 at `-O0`),
`rand`'s × 25173 by 22 of them (17 to 39), `__yalibc_tm` and `mktime` by 13, while `atoi`, `__format`,
`strftime`, `wcsftime` and the scanners shrink by a byte or two. A
`long` or `long long` `*` by a constant still calls its helper: `__mul32` is 0.8% of the
benchmark's instructions, all of it in `longs.c` and part of that by a variable.

The tests compile every program with this compiler, run it in the emulator and hold the run to the
output and exit status the test writes down — host clang's for the same program, captured once, or
the text's (§ Testing); they also hold the bytes of `.text` the generator counts to what the
assembler makes. The corpus programs under `tests/c/` run the same way behind drivers of their own
(`tests_gen_corpus.sysl`), each driver's expected output a literal beside it, except that
`format.c`, whose own `va_` macros walk the Bitty8 argument area, runs with a 16-bit `int` alone and
is held to the text; their code is 587 bytes (`list.c`), 627 (`strings.c`), 848 (`state.c`) and 974 (`format.c`), from 746, 830,
921 and 1151 with the pass off. Every program the tests run is run a second time compiled with the
pass off, over a C library compiled with it off, and held to the same output and exit status.

## Floating types

`float` is IEEE 754 binary32; `double` and `long double` are binary64, as clang has them for MSP430
(`long double` stays a type of its own: `long double` meeting `double` is `long double`, and the two
are not compatible). Arithmetic is IEEE's, in round to nearest, ties to even, with subnormals,
signed zeros and infinities, done by the runtime's helpers (`runtime.md` § Soft float) in the type of
the operands: `FLT_EVAL_METHOD` is 0, so `float` arithmetic is `float` arithmetic, rounded after
every operation. There is no other rounding mode and there are no exception flags, so the library's
`fenv.h` names `FE_TONEAREST` alone and no exception (`libc.md` § The floating-point environment),
`FLT_ROUNDS` is 1, and `#pragma STDC FENV_ACCESS`, dropped as every pragma is, changes nothing. Every NaN an operation makes is the canonical quiet NaN (`0x7FC00000`,
`0x7FF8000000000000`); negation, a sign flip, is the one operation that keeps a NaN's bits.

- **Constants.** A floating constant (C99 §6.4.4.2), decimal or hexadecimal (`0x1.8p3`, whose binary
  exponent is required), is a `double`, a `float` with `f` or `F`, a `long double` with `l` or `L`, and
  is rounded once, directly from its digits to its type, ties to even: `1.00000005960464477539062500001f`
  is `0x3F800001`, while the same digits as a `double` constant converted to `float` round twice and
  give `0x3F800000`. Subnormals are exact where the digits are (`0x1p-1074`, `4.9406564584124654e-324`),
  and the halfway points round to even (`2.4703282292062327e-324` is 0, one more in the last digit the
  smallest subnormal). Past the type's largest value a constant is an infinity, and a constant whose
  digits are not all zero that still rounds to zero is a zero; each is a **warning** in clang's words
  (`magnitude of floating-point constant too large for type 'double'; maximum is
  1.7976931348623157E+308`, `… too small for type 'float'; minimum is 1.40129846E-45`), and the
  program compiles. `#if` refuses a floating constant (§6.10.1p1).
- **Constant folding.** `+`, `-`, `*`, `/`, the comparisons, `!`, `&&`, `||`, `?:`, casts and the
  conversions are folded by the checker exactly as the generated code computes them — `float`
  operations rounded in binary32, the others in binary64, on the host, whose arithmetic is IEEE's —
  so a static initializer holds the bits a run would compute (the tests hold one to the other). A
  floating constant expression is an arithmetic constant (§6.6p8); see § The type checker for where
  an integer constant expression may hold one.
- **Conversions** (§6.3.1.4, §6.3.1.5). An integer converted to a floating type is rounded once,
  ties to even (`16777217` to `float` is 16777216, `9007199254740993` to `double` 2^53). A floating
  value converted to an integer type is truncated toward zero; to `_Bool` it is a test against zero
  (a NaN is 1). Where the truncated value is outside the type — undefined in C — Bitty8 answers by
  **saturating**: a 64-bit type takes the 64-bit conversion, a 32-bit one the 32-bit conversion, each
  giving its type's largest value past the top, its smallest under the bottom (0 for an unsigned
  type) and 0 for a NaN; a type narrower than 32 bits takes the signed 32-bit conversion and keeps
  its low bits, as a `long` narrows. Folded constants give the same answers. `float` to `double` is
  exact; `double` to `float` rounds, to an infinity past `FLT_MAX` and into the subnormals.
  **An arithmetic constant converted to or from a floating type is converted by the compiler**, at
  `-O0` as at `-O1`, in every context a conversion has — a cast, assignment, an initializer,
  `return`, an argument to a prototyped parameter (or the `double` an unprototyped `float` constant
  becomes), the usual arithmetic conversions of an operator or a comparison, a compound assignment,
  a conditional's arms — and the code loads the constant it becomes: `float f(void) { return 0; }`
  loads `0x00000000` into X:D, `x * 2` with a `float x` pushes `0x40000000`, `int i = -2.7;` stores
  -2, and none calls `__floatsisf`, `__fixdfsi`, `__truncdfsf2` or any other conversion helper. The
  value is the one the helper would give — rounded once to the format the type has on the target
  (binary32 for `float`, and under `-mdouble=32` for `double` and `long double` too), saturating out
  of range — so writing `2.0f` rather than `2` saves nothing. A NaN constant converted to a type of
  its own format keeps its sign, as the code, which has nothing to do, keeps it (`static float f =
  -NAN;` is `0xFFC00000`), and converted to the other format is the canonical NaN, as the helper
  makes it. A value that is not a constant still converts through its helper (`tests_float_fold.sysl`).
- **Calls.** A `float` argument passed through a prototype is four bytes; one passed to a variadic
  function or without a prototype is promoted to `double` (§6.5.2.2p6, p7), so `va_arg(ap, double)`
  reads it. `va_arg(ap, float)` — undefined, and warned of — reads that `double` and converts it, so
  the value is the one the caller passed and the next argument is still found; host clang's code on
  arm64 steps over the eight bytes but reads the low four as a `float` (`-2.75f` comes back as 0), so
  the tests hold this reading to the text.
- **What C99 refuses**, refused as clang refuses it: `%`, shifts, `~`, `&`, `|`, `^` and their
  assignments on a floating operand; a floating `switch` value, array index, case label, array size,
  enumerator or bit-field width (`the size of an array has the type 'double', which is not an integer
  type`); a bit-field of a floating type; a cast between a pointer and a floating type; assignment
  between a pointer and a floating type.

The tests (`tests_float.sysl`) hold every program to host clang's output, captured once (its `float`
and `double` are the same formats and, on its arm64 host, its `long double` is binary64 too), with
the pass on and off and under `-mint32`, printing each value as its bits (a NaN as `nan`, the host keeping payloads the
runtime does not): every operator on every pair of a `float` and a `double` edge set, the NaN
comparisons, the signed zeros, the constants at their halfway points, the subnormal and hexadecimal
constants, the conversions at every integer width's limits and halfway points, `float` to `double`
and back, calls, variadic promotion, struct members and returns, recursion, compound assignment
between every integer and floating combination, and `<float.h>`. What Bitty8 answers by its own
choice — the canonical NaN's bits and the saturating conversions — is held to the text. With the
default target the output of every `tests/c` program, `-S` and `-c` at `-O0` and `-O1` under every
`int` and `char`, and every member the eight sysroots had, is byte for byte what it was before the
floating types; the sysroots gain `float.h` and the runtime's six soft-float members.

### The printf family's floating conversions

The C library's `__format` reaches its floating formatter, `__yalibc_format_float`, only through a weak
import (`libc.md` § Floating conversions), so a program links the formatter when one of its units
imports it, and the generator writes `.global __yalibc_format_float` into a unit that may reach a floating
conversion: a direct call of `printf`, `fprintf`, `sprintf` or `snprintf` whose format argument is not
a string literal free of `a A e E f F g G` conversions (whatever their flags and length modifiers),
any call of `vprintf`, `vfprintf`, `vsprintf` or `vsnprintf` (whose arguments were gathered by a call
this unit cannot see), and any other use of one of the eight names — its address taken, in code or a
static initializer — which may become such a call. The names are the library's, C99 §7.1.3 reserving
them, so a unit's own function of one of them with internal linkage is not; and a call made inside
the definition of one of the eight — the library's own `printf` passing its arguments to `vfprintf` —
only forwards what its caller's unit already accounted for, and imports nothing. A program printing
only integers so links none of the floating code (`pff_the_units_that_import_the_formatter`,
`pff_a_program_printing_no_float_links_no_float_code`). A `-nostdlib` program that calls a function of
one of these names in such a way, with no library, finds the import undefined.

The scanf family is the same, apart: `__yalibc_scan` reaches the floating conversions, `__yalibc_scan_float`,
through a weak import of its own (`libc.md` § Formatted input), and the generator writes `.global
__yalibc_scan_float` into a unit that may reach one — a direct call of `scanf`, `fscanf` or `sscanf` whose
format argument is not a string literal free of `a A e E f F g G` conversions (suppressed or not,
whatever their width and length modifier), any call of `vscanf`, `vfscanf` or `vsscanf`, and any other
use of one of the six names — with the same exceptions. In a scanf format a scan list is passed over,
so `%[aeEfgG]` and `%[]f]` hold no conversion. A unit importing one family's conversions imports
nothing of the other's, and a call inside the definition of a function of either family forwards
(`scn_the_units_that_import_the_conversions`, `scn_a_program_reading_no_float_links_no_float_code`).

The wide families are read the same way, a wide literal (`L"…"`) one 16-bit character at a time, a
character past U+007F being none of a directive's: a `fwprintf`, `wprintf` or `swprintf` format with a
floating conversion, or any call of `vfwprintf`, `vwprintf` or `vswprintf`, imports
`__yalibc_format_float`, which `__yalibc_wformat` reaches through the same hook as `__format`; and a
`fwscanf`, `wscanf` or `swscanf` format with one, or any call of their `v` forms, imports the wscanf
family's own, `__yalibc_wscan_float` (`libc.md` § Multibyte and wide characters).

The narrow families' `%lc` and `%ls`, and the scanf family's `%l[`, are reached the same way: the
generator writes `.global __yalibc_format_wide` into a unit that may reach a printf family `%lc` or `%ls`
— `l` alone before `c` or `s`, `ll` being outside the set — and `.global __yalibc_scan_wide` into one that
may reach a scanf family `%lc`, `%ls` or `%l[`, a format that is not a literal and a `v` function
included, by the rules above. The wide families call both themselves and import neither
(`wio_the_units_that_import_the_wide_conversions`, `wio_a_program_links_only_what_it_calls`). The five
imports are `HOOKED` in `gen_float.sysl`, written in that order.

## The peephole pass

`peephole.sysl` rewrites a whole function — the frame's set-up and give-back and the `RET` included —
into code that leaves every register, flag and byte of memory a later instruction reads as it was.

- **Effects are data.** `effect` reads each `isa` instruction off `bitty8.md` §5 and §6: the
  registers and flags it reads and writes (ADC and SBC read C and the sticky Z), whether it reads or
  writes memory, and whether it is a call or anything else that moves control. A call of a C function
  reads only the stack; a runtime helper reads D and X too; every call writes A, B, X and the flags.
- **Liveness, not assumption.** Every rule that needs a register or flag dead asks `live_after`, which
  runs over the function's own branches and labels; a return reads the result (D, X too for a
  `long`, nothing for `void`), Y and SP. It is computed again after every rewrite.
- **Consecutive instructions only.** No rule matches across a label or moves code past one.
- **`volatile`.** In a function that reaches an object through a `volatile` type, no rule removes,
  merges or adds a memory read, so every access is made once, in order.
- **`setjmp` is a call like any other.** Its second return, through `longjmp`, gives back what the
  pass already assumes after any call: SP and Y as they were at the call, D the answer, A, B, X, the
  flags and memory unknown. The generator keeps nothing in a register across a call and no rule
  moves a store or a load over one, so no rule can hold a value the second return would contradict.

The rules, each with its soundness argument beside it in the source, and what they do to `libc.b8a`:

| Rule | What it rewrites | Fires | Bytes |
| --- | --- | --- | --- |
| `dead` | an instruction whose every write is dead | 165 | 252 |
| `pushed_copy` | `PUSH D … POP r` around a temporary: dropped, the word read where it was loaded from | 107 | 210 |
| `offset_fold` | `ADD B, #lo / ADC A, #hi / MOV X, D / LD r, [X+o]` → `MOV X, D / LD r, [X+k+o]` | 54 | 208 |
| `jump_next` | a branch to the next line | 85 | 170 |
| `load_to_pointer` | `LD D, m / MOV X, D` → `LD X, m` | 155 | 155 |
| `add_via_x` | `LD D, m / ADD / ADC / ST m2, D` (or `PUSH D`) → `LD X, m / INC X / ST m2, X` | 76 | 154 |
| `post_step` | `x++` whose old value is used: `MOV X, D / INC X / ST m, X` instead of a push and pop | 36 | 139 |
| `stack_adjust` | `ADD SP, #n` for n of −4 to −1 as pushes, 2 and 4 as `POP X` | 76 | 123 |
| `clear` | `LD D, #0` → `CLR D` (a byte has no `CLR`: `LD r, #0` stays) | 121 | 121 |
| `zero_test` | a test of D whose flags a load into D already set | 58 | 69 |
| `store_load` | `ST m, r / LD r, m` → `ST m, r` | 32 | 63 |
| `char_test` | `LD B, s / LD A, #0 / OR B, A` → `LD A, #0 / LD B, s` | 49 | 49 |
| `branch_over_jump` | `Jcc L1 / JR L2 / L1:` → `J!cc L2` | 8 | 16 |
| `jump_to_ret` | `JR L` where L is a `RET` | 12 | 12 |
| `high_test` | `LD B, #0 / op A, s / OR B, A` → `LD B, #0 / op A, s` | 7 | 7 |
| `unreachable` | lines after `JR` or `RET` no branch reaches | 3 | 0 |
| `push_mem` | `LD D, m / PUSH D` → `PUSH m` | 2396 | 2396 |
| `add_commuted` | `PUSH D / LD D, s / ADD D, [SP+0] / POP r` → `ADD D, s` (s a constant, a symbol's too) | 123 | 492 |

The library's C is 10856 bytes of `.text` with the pass, 12611 without (`libc.md` § Size budget), and runs
in fewer instructions: the allocator's fixed-seed stress test takes 10,271,227 steps against
12,308,945, `printf` across its buffer at every offset 145,251 against 191,504. The counts are the
first revision of the instruction set's, when `clear` wrote `CLR B / CLR A` and traded a step for a
byte. The two rules for the second revision's instructions are counted over the whole of
`libc.b8a` as b8cc now writes it (141 937 bytes with the pass, 151 588 without); there `clear` fires
nowhere, the generator writing `CLR D` itself.

The effect table the pass reasons with is `bitty8.md` §6 with H, the half carry, among the flags: an
8-bit `ADD` or `ADC` writes it, `DAA` and `PUSH F` read it, a call leaves it unknown, and a rule that
removes an `ADD`/`ADC` pair (`offset_fold`, `zero_test`, `add_via_x`, `post_step`) needs it dead too.
The rules know the second revision's instructions: `ADD D, #k` is an added constant as the pair is
(`add_via_x` only where `INC`/`DEC X` is shorter than its three bytes; never `ADD D, #s` of a symbol);
`CMP D, #0` is a test `zero_test` removes, and `ADD D`, `SUB D` and `NEG D` leave Z and N for all of
D, `ADC D` and `SBC D` a sticky Z; `pushed_copy` takes `PUSH m` as a push whose source is m, moves
every `[SP+o]` operand — `INC`/`DEC [SP+o]` (a write) and the operations on D among them — and where
an operation on D has no form for the source (`ADD D, [nn]`) writes its two byte operations, if H is
dead and the rewrite still runs fewer instructions, or as many in no more bytes (a multiplication by
a constant of many digits keeps its push, each pair costing an instruction and four bytes more than
the `ADD D, [SP+0]` it replaces); a constant becomes `ADD D, #nn`, `CMP D, #nn`, `SBC D, #nn` or `SBC r, #n`. `PUSH M` and `LEA
X` are not stack-neutral. An unsigned `<=` or `>`, which has no condition of its own, is compared the
other way round.

## Debug information

With `-g` (`compile_file(…, debug = true)` in the library) the generator writes the assembler's debug
directives (`asm.md` § Debug directives) around the same instructions it writes without it: every
`.file` after `.text` at the top, `.func` after each function's label and `.endfunc` after its last
line, and a `.loc` before the first instruction of each statement. Taking those lines out of a `-g`
unit gives the unit without `-g`, byte for byte, at `-O0` and `-O1`; no generator or peephole decision
reads them.

**Where a line entry goes.** A file is the one the place was read from — an `#include`d header's
statements are the header's — named as the preprocessor names it (`__FILE__`'s name), each name once,
numbered in the order first used. A place inside a macro's expansion is where the macro was used: the
body's tokens carry the use's place and an argument's tokens their own (`pp.sysl`), so a use spread
over lines has the line of the token each statement begins with.

| Entry | At |
| --- | --- |
| the function's line (where its definition begins) | its first instruction, the frame's set-up |
| an expression statement, `return`, `if`, `switch`, `goto`, `break`, `continue` | its first instruction |
| a block's declaration with an initializer | each declarator's initialization (an uninitialized or `static` one has no code and no entry) |
| `while` | the test, at the top of each iteration |
| `do … while` | the test, after the body |
| `for` | the first clause, the test at the top, the third clause after the body: three entries, often on one line |
| the closing `}` | what falling off the end runs and every `return` jumps to: `main`'s implicit 0 and the frame's give-back — in `main`, whose `return` jumps past the implicit 0, two entries, one at each |

An empty statement, a label (its statement has the entry) and a compound statement (its items do)
have none. A line past 65535 gets none; a line entry holds 16 bits.

**What the peephole pass does to an entry** (`peephole.sysl`, `run_tagged`). Entries ride beside the
function's lines and no rule reads them:

- an instruction rewritten in place keeps its entry;
- a removed instruction hands its entry to the line after it, so a statement whose first instruction
  went begins at its next one;
- of two entries meeting on one line the later stands: the earlier statement has no code left;
- a run of lines rewritten as a whole (`replace`) keeps its first line's entry at its start, and an
  entry inside the run goes to the line after it, as each line were removed;
- a line the pass adds after another (`clear`, `stack_adjust`) carries none, and the line after it
  keeps its own;
- an entry left after the last line is dropped.

So at `-O1` a statement can lose its entry: `if (c) continue;` is one conditional branch, the `if`'s,
and a `break` or `goto` to the very next instruction is removed with nothing left of it. An entry that
lands on a label is at the label's address; where two entries end at one address, the assembler keeps
the later.

**How far it goes.** Line entries, files and function ranges: enough to map an address to its
function and its `file:line`, a `file:line` to the addresses its statements begin at, and a function
to its range (`object-format.md` § Debug information). Local variables and types are not recorded. A
local is at `[SP+depth+offset]`, `depth` being the bytes pushed since the frame was set up: 0 where a
statement begins, but not inside one, where a debugger stepping by instruction stops, and the peephole
pass moves and drops pushes. A useful record needs that depth per address and each block's scope as an
address range carried through the pass as entries are — a design of its own. The debug section's
version byte and its record tags leave room for it.

## What is refused

Each of these is a diagnostic, never a misreading.

| Construct | Diagnostic |
| --- | --- |
| an unknown directive (`#warning`, `# 33 "x.c"`) | `unknown preprocessing directive '#warning'` |
| `_Complex` (not yet), `_Imaginary` (not at all: Annex G is optional) | `'_Complex' types are not supported yet`, `'_Imaginary' types are not supported` |
| `_Atomic` as a qualifier or a specifier, `_Thread_local` | `'_Atomic' is not supported yet` |
| an anonymous struct ending in a flexible array member inside a union (which clang takes) | `an anonymous struct ending in a flexible array member must be the last member of a struct` |
| a character array initialized by a string literal a `_Generic` chooses (§6.7.9p14 asks for the literal; clang takes it) | `the array type 'char [4]' needs a braced initializer` |
| an alignment past 1 (an extended one, C11 §6.2.8p3) | `an alignment of 2 bytes is not supported yet: every object is aligned to 1` |
| `_Alignof` of an expression (GNU's form, which `-pedantic-errors` refuses) | `'_Alignof' applied to an expression is a GNU extension` |
| the GNU designator range `[a ... b] =` | `designator ranges '[a ... b]' are not supported` |
| the GNU case range `case a ... b:` | `case ranges 'case a ... b:' are not supported` |
| an empty struct, enum or initializer list (C99 has none) | `a struct needs at least one member`, `an enum needs at least one enumerator`, `an initializer list needs at least one item` |
| no type specifier (C99 has no implicit `int`) | `expected a type, found 'x'` |
| an integer constant with no type: a decimal one without `u` past 9223372036854775807 (C99 gives a decimal constant no unsigned step, so `9223372036854775808` is never read as an `unsigned long long`) | `the integer constant '9223372036854775808' does not fit 'long long', and a decimal constant without 'u' has no unsigned type` |
| an integer constant past 64 bits, any base and suffix | `the integer constant '0x10000000000000000' is too large for any integer type` |
| a bit-field of `long long` or `unsigned long long` (C99 §6.7.2.1p4 leaves every type past `_Bool`, `int` and `unsigned int` to the implementation; this one takes every integer type up to `long`) | `bit-field 'b' has the type 'long long', and a bit-field's type is at most 32 bits wide` |
| a subscript in `__builtin_offsetof` that is not a constant, `c[i]` (clang's extension; C99 §7.17 asks for an address constant) | `a subscript in '__builtin_offsetof' must be an integer constant expression` |

The rest of what the checker reports is C99's or C17's own rules, which clang refuses too.

## Testing

`cc/`'s tests are the compiler's; the C library's are their own member, `libccheck/` (`libc.md`
§ Testing). Both run C programs through the harness in `harness.sysl`, which is library code so that
`libccheck` can call it: a program is compiled by this compiler over the library's headers, linked
behind `crt0.b8o` with `libc.b8a`'s members, `libb8host.b8a` and `libb8rt.b8a`, and run hosted in the
emulator.

- **`expect_run(text, out, exit = 0, out32 = None, exit32 = None, input = "", library = Core,
  signed_char = false, warned = false, steps, std = C17)`** runs `text` as `t.c`, read as the edition
  `std` (the library is built as C17 either way), with `int` 16 bits and 32
  (`-mint32`), each with the peephole pass on and off over a library built the same way — `library`
  is `Console` (the console members alone), `Core` (every member but the transcendental functions)
  or `Whole` — and with plain `char` signed when `signed_char`. Every run must print `out` and exit
  with `exit`; at a 32-bit `int`, `out32` and `exit32` where the test gives them. With `d32` the four
  variants run again under `-mdouble=32`, program and library alike, each printing `d32` (a program of
  floats prints the same both ways; `narrow_runs` runs one under `-mdouble=32` alone). A test whose output
  depends on plain `char` calls it once for each, with each literal. `expect_run_files` takes a
  `TestFiles` instead.
- **`expect_files(body, fixtures, names, want)`** runs a program beneath a scratch root holding
  `fixtures`, at both widths of `int`, and holds it to `want`, a `FilesOutcome` of its stdout, its
  stderr, its status and the files `names` as it leaves them (the last three default to empty, 0 and
  none).

An expected value is plainly right, or the text's where this document or `libc.md` gives Bitty8's own
answer, or captured once: a throwaway program built by host clang and run, its output pasted into the
test. **No helper of the harness runs a host compiler.**

**Every program the compiler's tests run is held to a literal.** The code generator's tests call
`runs(body, out, exit = 0, input = "")` (`tests_gen_support.sysl`): `body` after the prelude, through
`expect_run` over the console members. Their files wrap it with a prelude of their own (`bits_runs`,
`long_runs`, `fl_runs`, `ll_runs`); `tests_int32.sysl`'s `wide_runs` runs a program at a 32-bit `int`
alone; `tests_target.sysl`'s `both` runs it with plain `char` unsigned and then signed, each with its
literal; `tests_sysroot_config.sysl`'s `tuned_expect` holds a program under a tuned sysroot to a
`FilesOutcome`. The corpus drivers (`tests_gen_corpus.sysl`) carry their expected output as a literal
beside the driver, in the test. The literals were captured from host clang with the options the old
live comparison used — `clang -std=c99 -funsigned-char -fno-builtin -w` (`-fsigned-char` for the
signed half of `both`), the corpus with a `b8types.h` taking the fixed-width types from the host's
`<stdint.h>` — and the statuses modulo 256. Outputs too long to read in a test — the `float` and
`double` operator tables, the conversions at every integer width, the `long` and `long long`
comparison, operator and shift tables — are arrays of lines in `tests_gen_vectors.sysl`, read back
with `lines_text`. A new one is captured the same way: write the program, build it with host clang
with those options, run it, paste what it printed and its status.

**No test runs host clang, or any program but this toolchain's.** The front end's tests hold it to
what clang said, captured once and written in:

- **Preprocessing** (`tests_pp.sysl`, the driver's `-E` and `-D`/`-U` tests): what
  `clang -E -P -std=c99 -I inc` made of the program, read back with this package's lexer and spelled
  one space apart (`spell`), as a string beside the program.
- **Acceptance** (`tests_types.sysl`, `tests_variadic.sysl`): clang at Bitty8's widths —
  `clang --target=msp430 -funsigned-char -std=c99 -fsyntax-only -pedantic-errors` with
  `-Werror=incompatible-pointer-types`, `-Werror=int-conversion`,
  `-Werror=incompatible-pointer-types-discards-qualifiers` and `-Werror=pointer-sign`, `-std=c11` for a
  `_Static_assert` or `_Generic` probe, `-std=c17` for what C17 itself asks (`tests_c17.sysl`, whose
  `diagnostics_in(std, text)` checks under an edition and holds every diagnostic, and whose
  `-std=c99` lines keep C99's answers) — is recorded by the helper a test calls: `assert_checks` (clang
  accepts it), `assert_check_error` (clang refuses it too), `assert_bitty8_refuses` (clang accepts it;
  the refusal is Bitty8 C's own) and `assert_varargs_error` (accepted, but flagged under
  `-Werror=varargs`). `assert_type`, `assert_value` and `assert_offset` hold the checker to the type,
  value and packed offset clang's `_Generic`, `_Static_assert` and `__builtin_offsetof` confirmed, and
  `assert_type` holds b8cc's own `_Generic` to the same type, through a `_Static_assert` of it. A
  diagnostic clang also gives is held to its words and place as clang gave them (`-Wvarargs`'s eight
  lines, the qualified type's at the type name's first token where clang's is past `const `).
- **Prints** (`tests_parse.sysl`, `tests_corpus.sysl`): every print is a literal, and every literal was
  accepted by `clang -fsyntax-only -std=c99 -pedantic-errors -w`; the corpus's prints are the files
  under `tests/c/printed/`, and the corpus programs themselves were accepted as C99 and at Bitty8's
  widths.
- **Meaning** (`tests_precedence.sysl`): the value of `a op1 b op2 c` for every pair of operators, from
  `clang -std=c99 -w -Wno-parentheses`, as a table the parser's fully parenthesised print, compiled
  here and run, must reproduce.
- **The predefined macros** (`tests_target.sysl`): the lines of `clang --target=msp430 -dM -E` the
  target predefines, in its order.

A new expectation is captured the same way: run the clang command above once on the test's program,
by hand or from a throwaway test that prints what it gets, check it says what the design says, and
paste it in. A changed program or print is checked against clang so again before its literal changes.
