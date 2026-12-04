# mica

**mica** is a small C99 library — `string.h`, `ctype.h`, `stdlib.h`, `inttypes.h`, `stdio.h` (streams,
files, temporary files and the `printf` and `scanf` families with exact floating conversions), `math.h` (the exact functions and
the transcendental ones, each within 1 ulp, the float forms in float arithmetic of their own), `setjmp.h`, `assert.h`, `signal.h`, `locale.h` (the "C" locale), `time.h` (UTC, with a 64-bit `time_t`), `wchar.h` (its wide input and output and the wprintf and wscanf families among it) and `wctype.h` (UTF-8 multibyte characters of the Basic Multilingual Plane, ASCII classified) and the freestanding headers —
written as a portable core and a port for each target. It is the C library of the Bitty8 toolchain,
which builds it as `libc.b8a`; `docs/libc.md` describes it as Bitty8 builds it, and its § Porting is
the full account of what follows.

## Layout

| Directory | What is in it |
| --- | --- |
| `include/` | the public headers, portable templates: a `@NAME@` is written in by the port's sysroot builder — `int`'s width, the types of `size_t`, `intptr_t` and `int16_t`, the limits and scanf length modifiers that go with them, `BUFSIZ`, `FOPEN_MAX`, `FILENAME_MAX`, and `@CONFIG_HEADER@`, the port's configuration header |
| `src/ctype/`, `src/string/`, `src/stdlib/`, `src/stdio/`, `src/assert/`, `src/inttypes/`, `src/math/`, `src/signal/`, `src/locale/`, `src/time/`, `src/wchar/`, `src/wctype/` | each header's functions, one to a file, with the internals only that header uses |
| `src/internal/` | what several headers share: `__fp.h`, `__stdio.h`, `__mica_pack.c`, `__mica_unpack.c`, `__mica_fpwork.c` |
| `arch/bitty8/` | the Bitty8 port: `include/` (`errno.h`, `setjmp.h`, `sys/b8stubs.h`), `src/__port.h`, `src/*.s` and `src/int32/` |

The core is plain C99. Every internal name of it begins `__mica_` (`__MICA_` for a macro); a port's
own names keep its target's prefix. It assumes an 8-bit `char`, two's complement, a 64-bit `long
long`, IEEE binary64 `double` and binary32 `float` with their bytes least significant first, and works
with `int` 16 or 32 bits and plain `char` either way.

## Porting

A port supplies, as newlib's syscall layer does:

1. **`__port.h`**, the one header of the port's the core includes: the system stubs' declarations and
   `_open`'s `O_` flags, `__MICA_CONFIG_STREAM_BUFFER` and `__MICA_CONFIG_SINK_BUFFER`, the bytes
   of the streams' buffers and of printf's sink, and `__MICA_CYCLES_PER_SECOND`, what `_clock` counts
   in a second.
2. **The system stubs** `_read`, `_write`, `_open`, `_close`, `_lseek`, `_isatty`, `_unlink`, `_rename`,
   `_time`, `_clock`, `_exit`, `_abort` and `_sbrk`: a failing one answers −1 with `errno` set
   (`_isatty` answers 0; `_time` and `_clock`, which answer 64-bit values, all ones).
3. **`errno.h`**: `errno`, which the stubs store into, and the `E` numbers, `EBADF`, `EDOM`, `EINVAL`,
   `EMFILE`, `ENOMEM`, `ERANGE` and `ESPIPE` among them.
4. **`setjmp.h`, `setjmp` and `longjmp`.**
5. **The header templates' values** and the configuration header.
6. **The second names**: the `long double` forms of `math.h`'s functions and `strtold`, `nearbyint`,
   `ldexp` and `nexttoward` in each form — where `long double` is `double`, each the function it equals.

A port **may** supply its own member of the same name as one of these, which then takes the core's
place:

- **`__mica_float_hook`**: the core's refers to the floating formatter, so any program using printf
  links it; with weak imports, and a compiler that imports `__mica_format_float` into a unit that may
  print a floating value, a program printing only integers links none of it.
- **`__mica_scan_hook`**: the same for the scanf family's floating conversions, `__mica_scan_float`,
  which a compiler imports into a unit that may read a floating value; **`__mica_wscan_hook`** for the
  wscanf family's, `__mica_wscan_float`.
- **`__mica_wide_hook`** and **`__mica_scan_wide_hook`**: the same for the printf family's `%lc` and
  `%ls` (`__mica_format_wide`) and the scanf family's `%lc`, `%ls` and `%l[` (`__mica_scan_wide`).
- **The inner loops** `__mica_halve12`, `__mica_quadruple` (printf's) and `__mica_big_mul10`,
  `__mica_big_mul125`, `__mica_big_sub`, `__mica_big_half` (strtod's), over the structs of
  `src/internal/__fp.h`.

Bitty8's port supplies all of these, the hooks through weak imports and the loops in assembly.

`src/stdio/__format.c`, `__mica_scan.c` and `__mica_scan_float.c` and `src/time/strftime.c` are each
**built twice**: as they stand, the narrow functions, and with `__MICA_WIDE_BUILD` defined, the wide
ones (`__mica_wformat`, `__mica_wscan`, `__mica_wscan_float`, `wcsftime`), each a member of its own
(`docs/libc.md` § Porting). The
Bitty8 suite also builds the library with none of the optional ones — the core's own C in their place
— and holds printf's and strtod's hardest programs over it to the same output (`docs/libc.md`
§ Testing).

The Bitty8 compiler carries every file of these directories, read whole while it is compiled, and
names each one it builds from by its path here, in member order (`cc/sh/sysl/bitty8/cc/libc_sources.sysl`).
Its suite holds every file under them to being read by some configuration of the library, so a file
added here is named there in the same change (`docs/libc.md` § Porting).

## Provenance

mica is original work but for the files below, which are adapted from
[PDCLib](https://github.com/DevSolar/pdclib), the Public Domain C Library by Martin Baute and
contributors, released under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/) (its
`COPYING.CC0`), at commit `38b588d2f97ca5346ebebfd01f05f318ef116692` (PDCLib has no tags). CC0 asks
for no credit; each file gives it anyway, naming the upstream file and the commit. Nothing was taken
from PDCLib's third-party parts (dlmalloc, the IANA tzcode). Each adapted function was checked against
C99 and fitted to mica's conventions; where the upstream code was wrong for C99 or a poor fit for an
8-bit target, mica's is its own (`docs/libc.md` § Signals says where `abort` departs from PDCLib's).

| mica file | from PDCLib |
| --- | --- |
| `src/string/memchr.c` | `functions/string/memchr.c` |
| `src/string/strncat.c` | `functions/string/strncat.c` |
| `src/string/strspn.c` | `functions/string/strspn.c` |
| `src/string/strcspn.c` | `functions/string/strcspn.c` |
| `src/string/strpbrk.c` | `functions/string/strpbrk.c` |
| `src/string/strcoll.c` | `functions/string/strcoll.c` |
| `src/string/strxfrm.c` | `functions/string/strxfrm.c` |
| `src/stdlib/div.c` | `functions/stdlib/div.c` |
| `src/stdlib/atexit.c` | `functions/stdlib/atexit.c` and the loop of `functions/stdlib/exit.c` |
| `include/signal.h` | `platform/example/include/signal.h` |
| `src/signal/signal.c` | `platform/example/functions/signal/signal.c` |
| `src/signal/raise.c` | `platform/example/functions/signal/raise.c` |
| `include/locale.h` | `struct lconv` of `include/locale.h` |
| `libccheck/…/tests_libc_c99small.sysl` (the Bitty8 suite) | the TEST sections of the files above |

`strtok`, `isblank`, `iscntrl`, `isgraph`, `isprint`, `_Exit`, `getenv`, `system`, `abort`,
`setlocale` and `localeconv` are mica's own: PDCLib's `strtok` goes through its bounds-checked
`strtok_s` core, its `ctype.h` through a locale table, its `_Exit` flushes, its `getenv` and `system`
reach a POSIX host, its `abort` calls `exit`, and its `setlocale` loads locale files.

The rest of `stdio.h` — the scanf family's core, its scan list's membership test (which was adapted
from PDCLib's `IN_SCANSET` until the core was written over both character widths), its floating
conversions, its six entry points, `gets`, `freopen`, `tmpnam` and `tmpfile` — is mica's own.
PDCLib's `_PDCLIB_scan`
has no floating conversions, and against C99 its `%%` skips no white space, a `%c` that meets the end
before its width is counted as assigned, `%n` stores an `int` whatever its length modifier, a sign or
`0x` followed by the end is `EOF` rather than a matching failure, and a scan list with no closing `]`
runs past the format. Its `tmpnam` makes and removes a file to find a name, using `tmpfile`'s answer
unchecked, a null pointer when no file can be made; the example `tmpfile` loops for ever when an open
fails for any reason but an existing file; `gets` it does not have (C11 removed it); and its `freopen`
works through a `FILE` structure mica's is not.

`time.h` is mica's own, every file of it, written from C99 alone: nothing is taken from PDCLib,
whose time functions are largely the IANA tzcode, nor from anywhere else. So are the multibyte and
wide characters — `stdlib.h`'s multibyte functions, `wchar.h` and `wctype.h` — every file of them
written from C99 alone, the numeric conversions through mica's own `strtol` and `strtod` cores, the
wprintf and wscanf families through mica's own printf and scanf cores compiled a second time over
`wchar_t`, and `wcsftime` its own `strftime` compiled so.
