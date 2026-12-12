# yalibc, the Bitty8 C library

**yalibc** is a small freestanding-plus C library: enough for the test corpus, small programs and
games. It is a portable core of plain C99 with a port for each target (§ Porting); Bitty8's port
follows `abi.md`, and this document describes the library as Bitty8 builds it. yalibc's sources are a
repository of their own, [`edadma/yalibc`](https://github.com/edadma/yalibc) (ISC license), which Bitty8
carries as the git submodule `libc/`, pinned at the commit it builds and tests (`README.md` § Getting
the source); this document stays with Bitty8. Three archives ship:

| Archive | Contents | Written in |
| --- | --- | --- |
| `libb8rt.b8a` | `crt0` and the compiler's helpers (`runtime.md`) | assembly |
| `libc.b8a` | the headers' functions below | C, with assembly where noted |
| `libb8host.b8a` | the emulator's system stubs (`abi.md` § Stubs) | assembly |

Every function is its own archive member, so unused functions cost nothing.

`libc.b8a` is portable C, as newlib is: it reaches the system only through the stubs `sys/b8stubs.h`
declares (the port's `__port.h` is the one door, § Porting), and no member of it holds a TRAP (the test `libc_archive_holds_no_trap` decodes every one).
A target supplies the stubs: `libb8host.b8a`, from `sys/hosted/`, is the emulator's set, and a board
brings its own `sys/<board>/`. A hosted program links

```
b8ld -o prog.bin crt0.b8o prog.b8o libc.b8a libb8host.b8a libb8rt.b8a
```

in that order, because each archive is searched once (`object-format.md` § Linking): the C library
calls the stubs, and both call the runtime's helpers, while `crt0`, an object, is loaded first and
so its call of `exit` is already waiting when `libc.b8a` is searched.

`b8cc --make-sysroot DIR [-O0|-O1]` writes `crt0.b8o`, the three archives and these headers under
`include/` from the sources the compiler carries, `libc.b8a` compiled at the `-O` given, and
`b8cc --sysroot DIR prog.c` links that line itself (`cc.md` § The sysroot). The tests and the
sysroot build the archive from one list, `libc_members`. The compiler carries every file under
`libc/`'s directories, read whole while it is compiled (`embed_dir`); the lists of
`cc/…/libc_sources.sysl` name each source by its path under `libc/`, in member order, and the suite
holds every file there to being read by some configuration of the library (§ Porting).

## Startup (`crt0`, in `libb8rt`)

1. `LD SP, #__stack_top`.
2. Zero `.bss` (`__bss_start` to `__bss_end`).
3. Copy `.data` from `__data_load` to `__data_start` (`__data_size` bytes; nothing when loaded in
   place).
4. `CALL main` (no `argc`/`argv`).
5. Pass `main`'s result to `exit`.

`crt0` also supplies the `.vectors` section: RESET → `_start`, NMI → `__nmi`, TRAP → `__trap` and IRQ → `__irq`,
whose defaults in `libb8rt` halt. A program overrides any of the three by defining it. Nothing refers to
`_start`, so a link names `crt0.b8o` first as an object (`runtime.md` § Start-up).

## Headers and scope

| Header | Provides |
| --- | --- |
| `stddef.h` | `size_t`, `ptrdiff_t`, `wchar_t` (the unsigned type 16 bits wide, `abi.md` § Data types), `NULL`, `offsetof`; C11's `max_align_t` (§ C11's additions) |
| `stdalign.h` | C11's `alignas`, `alignof`, `__alignas_is_defined`, `__alignof_is_defined` (§ C11's additions) |
| `stdnoreturn.h` | C11's `noreturn` (§ C11's additions) |
| `complex.h` | **not installed.** yalibc has it whole (C11 §7.3: all 22 functions × `f` and `l`, 66 in all), but b8cc has no complex types and defines `__STDC_NO_COMPLEX__`, which lets an implementation leave the header out (§6.10.8.3); none of its functions is a member of `libc.b8a`. yalibc tests it with host clang (§ Testing) |
| `stdatomic.h` | **not installed.** yalibc has it (C17 §7.17), but b8cc has no atomic types and defines `__STDC_NO_ATOMICS__`, which lets an implementation leave the header out (§6.10.8.3); none of its functions (the fences, the `atomic_flag` operations) is a member of `libc.b8a`. yalibc tests it with host clang (§ Testing) |
| `uchar.h` | C11's `char16_t`, `char32_t`, `size_t`, `mbstate_t`, `mbrtoc16`, `c16rtomb`, `mbrtoc32`, `c32rtomb` (§ Unicode characters) |
| `threads.h` | C11's threads over the one thread a program has: `thrd_`, `mtx_`, `cnd_`, `tss_` and `call_once`, `thread_local`, `ONCE_FLAG_INIT`, `TSS_DTOR_ITERATIONS` (§ Threads) |
| `fenv.h` | C17 §7.6 over one rounding direction and no exception flag: `fenv_t`, `fexcept_t`, `FE_TONEAREST`, `FE_ALL_EXCEPT` (0), `FE_DFL_ENV` and the 11 functions (§ The floating-point environment) |
| `iconv.h`, `libintl.h`, `nl_types.h`, `monetary.h`, `fmtmsg.h`, `syslog.h` | POSIX.1-2024's text and message headers: `iconv_t` and `iconv_open`, `iconv`, `iconv_close`; the six gettext functions, `textdomain`, `bindtextdomain`, `bind_textdomain_codeset` and `TEXTDOMAIN_MAX`; `nl_catd`, `nl_item`, `NL_SETD`, `NL_CAT_LOCALE` and `catopen`, `catgets`, `catclose`; `strfmon`; `fmtmsg` and its `MM_` macros; `openlog`, `syslog`, `closelog`, `setlogmask` and the `LOG_` macros (§ Text and messages) |
| `stdint.h` | `int8_t` … `uint64_t`, the least and fast types, `intmax_t`, `uintmax_t`, `intptr_t`, limits (`SIG_ATOMIC_MIN` (-127 - 1) and `SIG_ATOMIC_MAX` 127 among them: `sig_atomic_t` is `signed char`, the one width the CPU accesses atomically, as `signal.h` declares it; `WCHAR_MIN`, `WCHAR_MAX`, `WINT_MIN` and `WINT_MAX`, `wint_t` being `unsigned int`, as `wchar.h` and `wctype.h` declare it), `INT8_C` … `UINTMAX_C` |
| `inttypes.h` | `stdint.h`, the `PRI` and `SCN` macros, `imaxdiv_t`, `imaxabs`, `imaxdiv`, `strtoimax`, `strtoumax`, `wcstoimax`, `wcstoumax` |
| `stdbool.h` | `bool`, `true`, `false` |
| `iso646.h` | the eleven alternative spellings: `and`, `and_eq`, `bitand`, `bitor`, `compl`, `not`, `not_eq`, `or`, `or_eq`, `xor`, `xor_eq` |
| `limits.h` | `CHAR_BIT`, `MB_LEN_MAX` (3: § Multibyte and wide characters), `INT_MAX`, `LONG_MAX`, `LLONG_MAX`, …, POSIX's `SSIZE_MAX` (32767) and `RE_DUP_MAX` (255) |
| `float.h` | every characteristic of C99 §5.2.4.2.2: `FLT_RADIX`, `FLT_ROUNDS`, `FLT_EVAL_METHOD`, `DECIMAL_DIG`, and `FLT_`, `DBL_` and `LDBL_` `MANT_DIG`, `DIG`, `MIN_EXP`, `MIN_10_EXP`, `MAX_EXP`, `MAX_10_EXP`, `MAX`, `EPSILON`, `MIN` (§ float.h); C11's `DECIMAL_DIG`, `HAS_SUBNORM` and `TRUE_MIN` of each (§ C11's additions) |
| `stdarg.h` | `va_list` (a `char *`), `va_start`, `va_arg`, `va_end`, `va_copy` |
| `string.h` | `memcpy`, `memmove`, `memset`, `memcmp`, `memchr`, `strlen`, `strcpy`, `strncpy`, `strcat`, `strncat`, `strcmp`, `strncmp`, `strcoll`, `strxfrm`, `strchr`, `strrchr`, `strstr`, `strspn`, `strcspn`, `strpbrk`, `strtok`, `strerror`; POSIX's `memccpy`, `memmem`, `stpcpy`, `stpncpy`, `strdup`, `strndup`, `strnlen`, `strlcpy`, `strlcat`, `strtok_r`, `strerror_r` (§ POSIX strings) |
| `ctype.h` | `isalpha`, `isdigit`, `isalnum`, `isspace`, `isblank`, `iscntrl`, `isgraph`, `isprint`, `isupper`, `islower`, `isxdigit`, `ispunct`, `toupper`, `tolower`; POSIX's `locale_t` and the fourteen with a locale object, `isalnum_l` … `toupper_l` (§ Locale objects) |
| `stdlib.h` | `size_t`, `wchar_t`, `div_t`, `abs`, `labs`, `llabs`, `div`, `ldiv`, `lldiv`, `atoi`, `atol`, `atoll`, `strtol`, `strtoul`, `strtoll`, `strtoull`, `atof`, `strtod`, `strtof`, `strtold` (§ strtod), `rand`, `srand`, `malloc`, `free`, `calloc`, `realloc`, `qsort`, `bsearch`, `atexit`, `exit`, `_Exit`, `abort`, `getenv`, `system`, `MB_CUR_MAX`, `mblen`, `mbtowc`, `wctomb`, `mbstowcs`, `wcstombs` (§ Multibyte and wide characters); C11's `aligned_alloc`, `at_quick_exit`, `quick_exit` (§ C11's additions); POSIX's `setenv`, `unsetenv` (§ The environment), `rand_r`, `drand48`, `erand48`, `lrand48`, `nrand48`, `mrand48`, `jrand48`, `srand48`, `seed48`, `lcong48` (§ Pseudo-random numbers), | `stdlib.h` | `size_t`, `wchar_t`, `div_t`, `abs`, `labs`, `llabs`, `div`, `ldiv`, `lldiv`, `atoi`, `atol`, `atoll`, `strtol`, `strtoul`, `strtoll`, `strtoull`, `atof`, `strtod`, `strtof`, `strtold` (§ strtod), `rand`, `srand`, `malloc`, `free`, `calloc`, `realloc`, `qsort`, `bsearch`, `atexit`, `exit`, `_Exit`, `abort`, `getenv`, `system`, `MB_CUR_MAX`, `mblen`, `mbtowc`, `wctomb`, `mbstowcs`, `wcstombs` (§ Multibyte and wide characters); C11's `aligned_alloc`, `at_quick_exit`, `quick_exit` (§ C11's additions); POSIX's `setenv`, `unsetenv` (§ The environment), `rand_r`, `drand48`, `erand48`, `lrand48`, `nrand48`, `mrand48`, `jrand48`, `srand48`, `seed48`, `lcong48` (§ Pseudo-random numbers), `posix_memalign`, `reallocarray` (§ Memory allocation), `qsort_r`, `putenv`, `secure_getenv` (§ The environment), `random`, `srandom`, `initstate`, `setstate` (§ Pseudo-random numbers), `a64l`, `l64a`, `getsubopt` (§ POSIX utilities) |
| `wchar.h` | `wchar_t`, `size_t`, `mbstate_t`, `wint_t`, `NULL`, `WCHAR_MIN`, `WCHAR_MAX`, `WEOF`; `wcstod`, `wcstof`, `wcstold`, `wcstol`, `wcstoll`, `wcstoul`, `wcstoull`; `wcscpy`, `wcsncpy`, `wmemcpy`, `wmemmove`, `wcscat`, `wcsncat`, `wcscmp`, `wcscoll`, `wcsncmp`, `wcsxfrm`, `wmemcmp`, `wcschr`, `wcscspn`, `wcspbrk`, `wcsrchr`, `wcsspn`, `wcsstr`, `wcstok`, `wmemchr`, `wcslen`, `wmemset`; `btowc`, `wctob`, `mbsinit`, `mbrlen`, `mbrtowc`, `wcrtomb`, `mbsrtowcs`, `wcsrtombs`; `struct tm`, `wcsftime`; `fwprintf`, `wprintf`, `swprintf`, `vfwprintf`, `vwprintf`, `vswprintf`, `fwscanf`, `wscanf`, `swscanf`, `vfwscanf`, `vwscanf`, `vswscanf`; `fgetwc`, `getwc`, `getwchar`, `fgetws`, `fputwc`, `putwc`, `putwchar`, `fputws`, `ungetwc`, `fwide` (§ Multibyte and wide characters, § Streams) — all of C99 §7.24 |
| `wctype.h` | `wint_t`, `wctrans_t`, `wctype_t`, `WEOF`, `iswalnum` … `iswxdigit`, `iswctype`, `wctype`, `towlower`, `towupper`, `towctrans`, `wctrans` — ASCII alone classified and mapped, the "C" locale's (§ Multibyte and wide characters) — all of C99 §7.25; POSIX's `locale_t` and the eighteen with a locale object, `iswalnum_l` … `wctrans_l` (§ Locale objects) |
| `signal.h` | `sig_atomic_t`, `SIG_DFL`, `SIG_ERR`, `SIG_IGN`, `SIGABRT`, `SIGFPE`, `SIGILL`, `SIGINT`, `SIGSEGV`, `SIGTERM`, `signal`, `raise` (§ Signals) |
| `locale.h` | `struct lconv`, `NULL`, the `LC_` macros, `setlocale`, `localeconv` — the "C" locale alone (§ Locales); POSIX's `LC_MESSAGES`, the `LC_*_MASK` macros, `locale_t`, `LC_GLOBAL_LOCALE`, `newlocale`, `duplocale`, `freelocale`, `uselocale`, `getlocalename_l` (§ Locale objects) |
| `time.h` | `NULL`, `CLOCKS_PER_SEC`, `size_t`, `clock_t`, `time_t`, `struct tm`, `clock`, `difftime`, `mktime`, `time`, `asctime`, `ctime`, `gmtime`, `localtime`, `strftime` — UTC, the one time zone (§ Time) — all of C99 §7.23; POSIX's `gmtime_r`, `localtime_r`, `strptime` and C23's `timegm` (§ Time); POSIX's `struct timespec`, `clockid_t`, `CLOCK_REALTIME`, `CLOCK_MONOTONIC`, `CLOCK_PROCESS_CPUTIME_ID`, `TIMER_ABSTIME`, `clock_gettime`, `clock_getres`, `clock_nanosleep`, `nanosleep`, and C17's `timespec_get` with `TIME_UTC` (§ Clocks and sleeping) |
| `math.h` | the functions whose results are exact or correctly rounded by definition, and the transcendental functions within 1 ulp (§ Transcendental functions), in double, `f` and `l` forms; the classification and comparison macros; `HUGE_VAL`, `INFINITY`, `NAN`, `FP_` and `MATH_` macros, `float_t`, `double_t` (§ math.h) |
| `stdio.h` | `FILE`, `stdin`, `stdout`, `stderr`, `fopen`, `freopen`, `fclose`, `fflush`, `setvbuf`, `setbuf`, `fgetc`, `getc`, `getchar`, `fgets`, `gets` (declared under `-std=c99` alone), `ungetc`, `fputc`, `putc`, `putchar`, `fputs`, `puts`, `fread`, `fwrite`, `fpos_t`, `fseek`, `ftell`, `rewind`, `fgetpos`, `fsetpos`, `feof`, `ferror`, `clearerr`, `remove`, `rename`, `tmpfile`, `tmpnam`, `L_tmpnam`, `TMP_MAX`, `perror`, `fprintf`, `printf`, `sprintf`, `snprintf`, `vfprintf`, `vprintf`, `vsprintf`, `vsnprintf`, `fscanf`, `scanf`, `sscanf`, `vfscanf`, `vscanf`, `vsscanf` (§ Streams) — all of C99 §7.19; POSIX's `ssize_t`, `getline`, `getdelim`, `asprintf`, `vasprintf` (§ POSIX input and output), `fmemopen`, `open_memstream` (§ Memory streams), `fileno`, `fdopen` (§ Descriptors), `flockfile`, `ftrylockfile`, `funlockfile`, `getc_unlocked`, `getchar_unlocked`, `putc_unlocked`, `putchar_unlocked` (§ Stream locks) |
| `errno.h` | `errno`, and the `E` numbers of `abi.md` § System calls |
| `sys/b8stubs.h` | the system stubs of `abi.md` § Stubs and `_open`'s `O_` flags (Bitty8's own header) |
| `setjmp.h` | `jmp_buf`, `setjmp`, `longjmp` (assembly: saves SP, Y and the return address; § Non-local jumps) |
| `assert.h` | `assert` (writes the expression, file, line and function on `stderr`, then `abort`; § Diagnostics); C11's `static_assert` |
| `strings.h` | POSIX's `size_t`, `ffs`, `ffsl`, `ffsll`, `strcasecmp`, `strncasecmp` (§ POSIX strings), `locale_t`, `strcasecmp_l`, `strncasecmp_l` (§ Locale objects; `string.h` has `strcoll_l`, `strxfrm_l` and `strerror_l`, `wchar.h` `wcscasecmp_l`, `wcsncasecmp_l`, `wcscoll_l` and `wcsxfrm_l`, `time.h` `strftime_l`) |
| `endian.h` | POSIX's `BYTE_ORDER`, `LITTLE_ENDIAN`, `BIG_ENDIAN`, `uint16_t`, `uint32_t`, `uint64_t`, `htobe16` … `le64toh` (§ Byte order) |
| `sys/socket.h` | of POSIX's, what needs no system: `sa_family_t`, `socklen_t`, `struct sockaddr`, `struct sockaddr_storage`, `AF_UNSPEC`, `AF_UNIX`, `AF_INET`, `AF_INET6` (§ Internet addresses) |
| `netinet/in.h` | POSIX's `in_port_t`, `in_addr_t`, `struct in_addr`, `struct sockaddr_in`, `struct in6_addr`, `struct sockaddr_in6`, `in6addr_any`, `in6addr_loopback`, `IN6ADDR_ANY_INIT`, `IN6ADDR_LOOPBACK_INIT`, the `IPPROTO_` numbers, `INADDR_ANY`, `INADDR_BROADCAST`, `INET_ADDRSTRLEN`, `INET6_ADDRSTRLEN`, the `IN6_IS_ADDR_` tests, `htonl`, `htons`, `ntohl`, `ntohs` (§ Internet addresses) |
| `arpa/inet.h` | `netinet/in.h`, `inet_pton`, `inet_ntop`, `inet_addr`, `inet_ntoa` (§ Internet addresses) |
| `libgen.h` | POSIX's `basename`, `dirname` (§ Path names) |
| `search.h` | POSIX's `ENTRY`, `ACTION`, `VISIT`, `posix_tnode`, `size_t`, `hcreate`, `hsearch`, `hdestroy`, `lfind`, `lsearch`, `tsearch`, `tfind`, `tdelete`, `twalk`, `insque`, `remque` (§ Search tables) |
| `fnmatch.h` | POSIX's `FNM_NOMATCH`, `FNM_PATHNAME`, `FNM_PERIOD`, `FNM_NOESCAPE`, `FNM_CASEFOLD`, `FNM_IGNORECASE`, `fnmatch` (§ Pattern matching) |
| `regex.h` | POSIX's `size_t`, `regoff_t`, `regex_t`, `regmatch_t`, `REG_EXTENDED`, `REG_ICASE`, `REG_NEWLINE`, `REG_NOSUB`, `REG_MINIMAL`, `REG_NOTBOL`, `REG_NOTEOL`, the thirteen error codes `REG_NOMATCH` … `REG_BADRPT`, `regcomp`, `regexec`, `regerror`, `regfree` (§ Regular expressions) |
| `unistd.h` | POSIX's `size_t`, `ssize_t`, `off_t`, `NULL`, `STDIN_FILENO`, `STDOUT_FILENO`, `STDERR_FILENO`, `SEEK_SET`, `SEEK_CUR`, `SEEK_END`, `read`, `write`, `close`, `lseek`, `isatty`, `unlink`, `_exit` (§ Descriptors), `sleep` (§ Clocks and sleeping), `getopt`, `optarg`, `optind`, `opterr`, `optopt` (§ Command options), `pid_t`, `uid_t`, `gid_t`, `intptr_t`, `_POSIX_VERSION`, `_POSIX2_VERSION`, the `_POSIX_` options, `F_OK`, `R_OK`, `W_OK`, `X_OK`, the `_SC_`, `_PC_` and `_CS_` names, `sysconf`, `pathconf`, `fpathconf`, `confstr` (§ Configuration), `environ` (§ The environment) |
| `sys/types.h` | POSIX's types (`blkcnt_t` … `useconds_t`), each under the `__YALIBC_<TYPE>` guard every other header declaring it uses (§ Configuration) |
| `sys/un.h` | POSIX's `sa_family_t`, `struct sockaddr_un` (108 bytes of `sun_path`) |
| `sys/uio.h` | POSIX's `struct iovec`, `size_t`, `ssize_t`, `readv`, `writev` (§ Descriptors). The rest of the descriptor functions are declared where POSIX puts them: `dup` … `lockf` in `unistd.h`, `fcntl`, `openat`, `posix_fadvise`, `posix_fallocate` in `fcntl.h`, `umask` in `sys/stat.h`, `dprintf`, `vdprintf`, `fseeko`, `ftello` in `stdio.h` |
| `netinet/tcp.h` | POSIX's `TCP_NODELAY` |
| `cpio.h`, `tar.h` | POSIX's archive constants: `C_IRUSR` … `MAGIC`; `TMAGIC` … `TOEXEC` |
| `fcntl.h` | POSIX's `mode_t`, `off_t`, `O_RDONLY`, `O_WRONLY`, `O_RDWR`, `O_ACCMODE`, `O_CREAT`, `O_TRUNC`, `O_APPEND`, `O_EXCL`, `SEEK_SET`, `SEEK_CUR`, `SEEK_END`, the permission bits `S_IRWXU` … `S_IXOTH`, `open`, `creat` (§ Descriptors; the port's header, its values the stubs') |
| `langinfo.h` | POSIX's `nl_item`, `locale_t`, the 79 items `CODESET` … `CRNCYSTR`, `nl_langinfo`, `nl_langinfo_l` (§ Locale objects) |
| `sys/stat.h` | POSIX's `struct stat`, `st_atime`, `st_mtime`, `st_ctime`, `dev_t`, `ino_t`, `mode_t`, `nlink_t`, `uid_t`, `gid_t`, `off_t`, `blksize_t`, `blkcnt_t`, `S_IFMT` and the seven `S_IF` file types, `S_ISBLK` … `S_ISSOCK`, `S_TYPEISMQ`, `S_TYPEISSEM`, `S_TYPEISSHM`, the permission bits `S_IRWXU` … `S_IXOTH`, `S_ISUID`, `S_ISGID`, `S_ISVTX`, `fstat`, `stat`, `lstat`, and `time.h`'s names (§ File status); `fstatat`, `chmod`, `fchmod`, `fchmodat`, `mkdir`, `mkdirat`, `mkfifo`, `mkfifoat`, `mknod`, `mknodat`, `utimensat`, `futimens` (§ Paths) |
| `sys/statvfs.h` | POSIX's `struct statvfs`, `fsblkcnt_t`, `fsfilcnt_t`, `ST_RDONLY`, `ST_NOSUID`, `statvfs`, `fstatvfs` (§ Paths) |
| `sys/time.h` | POSIX's `struct timeval`, `time_t`, `suseconds_t`, `utimes` (§ Paths); `select` and `fd_set` are not here |

`int16_t` and `uint16_t` are `int` and
`unsigned int` (clang's msp430 headers make them `short`; the widths are the same), `int32_t`
and `uint32_t` are `long` and `unsigned long` at either width of `int` (written in, as yalibc's
templates leave the type to the port; its LP64 host runner makes them `int`), and `int64_t`, `uint64_t`, `intmax_t` and `uintmax_t`
are `long long` and `unsigned long long`, as clang's are; each least and fast type is the exact type
of its width. `limits.h` has `LONG_MIN`, `LONG_MAX`, `ULONG_MAX`, `LLONG_MIN`, `LLONG_MAX` and
`ULLONG_MAX`, and `stdint.h` the limits of every one of its types and the `INTn_C` and `UINTn_C`
macros, each making a constant of its type's promotion (`UINT16_C(c)` is `c ## U` beside a 16-bit
`int` and `c` beside a 32-bit one, the one value written in for the width). `inttypes.h` gives the
`PRI` macros for every type of `stdint.h` (`PRId64` is `"lld"`, `PRIdMAX` `"jd"`; a type narrower than
`int` takes `hh` or `h`, which its promoted argument reads the same); the `SCN` macros name each type's own
type, which scanf stores exactly (`SCNd32` is `"ld"`, as `PRId32` is; `SCNd16` and `SCNdPTR` are `"d"` beside a 16-bit
`int`, where `int16_t` and `intptr_t` are `int`, and `"hd"` beside a 32-bit one, where they are
`short` — written in for the width, as `UINT16_C` is); `wcstoimax` and `wcstoumax` are declared with
`wchar_t`'s own type, written in, so that `inttypes.h` names no `wchar_t` (C99 §7.8.2.4 has a program
include `stddef.h` or `wchar.h` for it). `offsetof` is the compiler's `__builtin_offsetof` (`cc.md` § The type
checker), so it is an integer constant expression, as C99 §7.17 asks.

**`float.h`** describes `float` as IEEE binary32 and `double` and `long double` as binary64
(`cc.md` § Floating types), each characteristic being the compiler's predefined macro of the same
name (`FLT_MAX` is `__FLT_MAX__`, `3.40282347e+38F`), as clang's and gcc's `float.h` have it: so the
values are clang's for MSP430 and the header depends on no configuration.

| | `FLT_` | `DBL_` and `LDBL_` |
| --- | --- | --- |
| `MANT_DIG`, `DIG` | 24, 6 | 53, 15 |
| `MIN_EXP`, `MIN_10_EXP` | −125, −37 | −1021, −307 |
| `MAX_EXP`, `MAX_10_EXP` | 128, 38 | 1024, 308 |
| `MAX` | `3.40282347e+38F` | `1.7976931348623157e+308` (`L` for `LDBL_`) |
| `EPSILON` | `1.19209290e-7F` | `2.2204460492503131e-16` |
| `MIN` | `1.17549435e-38F` | `2.2250738585072014e-308` |

`FLT_RADIX` is 2, `DECIMAL_DIG` 17, `FLT_EVAL_METHOD` 0 (each operation in its operands' type) and
`FLT_ROUNDS` 1, to nearest, the one rounding mode there is, and `fenv.h` says so (§ The
floating-point environment). The library's
floating code — `printf`'s conversions, `strtod` and `math.h` — is § Floating point.

**With a 32-bit `int`** (`b8cc -mint32`, `abi.md` § The 32-bit int) the headers are written in for
it (§ Configuration): `size_t`, `ptrdiff_t` and `wchar_t` are `unsigned short`, `short` and
`unsigned short`; `WCHAR_MIN` and `WCHAR_MAX` are `int` constants (0, 65535) and `WINT_MAX` is
0xFFFFFFFFu; `limits.h`'s
`INT_MIN`, `INT_MAX` and `UINT_MAX` and `stdint.h`'s `int16_t`, `uint16_t`, `intptr_t` and
`uintptr_t` are the 32-bit `int`'s, and a limit of a type that then promotes to `int`
(`USHRT_MAX`, `UINT16_MAX`, `UINTPTR_MAX`, `SIZE_MAX`) is an `int` constant, 65535, as C99
§5.2.4.2.1 and §7.18.2 ask. A sysroot built with `-mint32` holds a library compiled so and headers
written so. The sources are the same for both widths; where one must differ it tests the macros:
`__format.c` reads a pointer (`%s`, `%p`) as the one word it is, apart from an `int`'s two, and
converts an `h` argument to `short`; `rand`'s state is an `unsigned short`, so its sequence is the
same at either width. `stdlib.h` keeps `RAND_MAX` 32767, and `div_t`'s members are the `int` of the width.

`string.h`, `ctype.h`, `stdlib.h`, `signal.h`, `locale.h` and `time.h` are written in C, one function to a file under `libc/src/`'s
directory for the header, and compiled by `cc`. `string.h` compares bytes as `unsigned char`; `strchr` and `strrchr` look for `(char)c`,
the terminating NUL included, and `memchr` for `(unsigned char)c` among exactly `n` bytes (C99
§7.21.5.1). `strncat` appends at most `n` characters and then a NUL, so `dst` gains at most `n + 1`
bytes (§7.21.3.2). `strspn`, `strcspn` and `strpbrk` take an empty set as spanning nothing,
rejecting nothing and holding nothing. `strtok` (§7.21.5.8) keeps where it stopped in one static
pointer: it skips the delimiters, writes a NUL over the one ending the token and starts there next
time, with whatever set that call gives; after the last token every call with a null first argument
gives `NULL` until a new string, as does a first call with no string at all. `strcoll` is `strcmp`
and `strxfrm` copies the string, the "C" locale's collation being byte order (§7.21.4.3, §7.21.4.5):
`strxfrm` writes only when the string and its NUL fit in `n` bytes, and answers the length either way.
`ctype.h` is the "C" locale, which is ASCII: an argument is `EOF` or an
`unsigned char` value, every byte from 128 up is in no class, and `toupper` and `tolower` leave
anything but a letter, `EOF` included, unchanged. The control characters are 0 to 31 and 127, the
printing ones space to `~` (`isgraph` without the space), and `isblank` is space and tab (§7.4.1).

**Plain `char` may be signed** (`b8cc -fsigned-char`, `cc.md` § The target). `limits.h`'s `CHAR_MIN`
and `CHAR_MAX` follow it by `__CHAR_UNSIGNED__`; nothing else in the headers depends on it. The
library is built with plain `char` unsigned and every function answers the same for a program
compiled either way: the comparisons are of `unsigned char`, `strchr` and `strrchr` compare `char`
with `char`, and a negative value given to a ctype function (a plain `char` from 0x80 up, passed
without the `unsigned char` cast C asks for) is in no class, as the byte is.

`stdlib.h` has `NULL`, `size_t`, `wchar_t` (the type `stddef.h` names, each header guarded by `__YALIBC_WCHAR_T` so both may be included, C99 §7.20p2), `div_t`, `ldiv_t`, `lldiv_t`, `EXIT_SUCCESS` (0), `EXIT_FAILURE` (1), `RAND_MAX`
(32767) and `abs`, `labs`, `llabs`, `div`, `ldiv`, `lldiv`, `atoi`, `atol`, `atoll`, `strtol`, `strtoul`,
`strtoll`, `strtoull`, `atof`, `strtod`, `strtof`, `strtold` (§ strtod), `rand`, `srand`, `malloc`,
`free`, `calloc`, `realloc` (§ Memory allocation), `qsort`, `bsearch`, `atexit`, `exit`, `_Exit`,
`abort` (§ Streams, § Signals), `getenv` and `system`. A Bitty8 program has no environment and no
command processor: `getenv` answers `NULL` for every name until `setenv` puts one in (§7.20.4.5, § The environment), `system(NULL)` answers 0, which
says there is no command processor, and `system` of any command answers −1, having run nothing and
leaving `errno` alone (§7.20.4.6 leaves that value to the implementation). `atoi`,
`atol` and `atoll` skip `isspace` bytes, take one `+` or `-`, and read decimal digits up to the first byte that
is not one; no digits give 0, and a value outside `int` (`long`, `long long`) is undefined (C99 §7.20.1).
`strtoll` and `strtoull` read as `strtol` and `strtoul` do, in 64 bits, through their own core,
`__yalibc_strtoll`, so a program converting to `long` links no 64-bit code; out of range they answer
`LLONG_MAX` or `LLONG_MIN` and `ULLONG_MAX`. `inttypes.h`'s `strtoimax` and `strtoumax` are calls of
them, and `imaxabs` and `imaxdiv` are `llabs` and `lldiv` over `intmax_t`, each its own member. Both
cores, and `strtod`'s, also read a wide string for `wchar.h`'s `wcstol` and its fellows (§ Multibyte
and wide characters).
`strtol` and `strtoul` share one internal member, `__yalibc_strto`, which reads C99 §7.20.1.4's subject
sequence: white space, a sign, then digits of the base — base 0 reads `0x` or `0X` as 16, a leading
`0` as 8, else 10, and base 16 may begin with `0x` — where a `0x` with no hexadecimal digit after it
is the subject `0`. The end pointer, when given, is left past the subject, or at the string itself
when there are no digits (or the base is outside 2 to 36). Out of range, `strtol` answers `LONG_MAX`
or `LONG_MIN` by the sign and `strtoul` `ULONG_MAX`, each setting `errno` to `ERANGE` with every digit
read; `strtoul` negates a minus sign's value as an `unsigned long` (`"-1"` is `ULONG_MAX`, no error).
`errno` is set for nothing else: no digits leave it alone, where the host's library sets EINVAL.
`div`, `ldiv`, `lldiv` and `imaxdiv` round their quotient toward zero, so the remainder has the
numerator's sign. `qsort` is a heapsort — O(n log n)
comparisons on any input, no recursion, no memory beyond its frame — so equal elements may end in
any order; `bsearch` passes the key as the first argument of every comparison (C99 §7.20.5.1).

**POSIX.1-2024.** Beside C99, yalibc has the functions of POSIX.1-2024 that need no system (§ POSIX
strings, § The environment, § Memory streams, § POSIX input and output, § Byte order, § Internet
addresses, § Path names, § Search tables, § Pattern matching, § Regular expressions, § Command
options, § Descriptors, § Clocks and sleeping, § File status, and the additions to
§ Pseudo-random numbers, § Memory allocation and § Time). b8cc has no
strict-ISO mode, so their declarations are not hidden behind a feature-test macro: a C99 header
declares them always, as glibc's does by default. Each is its own member, so a program calling none
of them links what it linked before them, but for the memory streams' door into the stream core
(§ Memory streams), one byte of `.text` in each of `__yalibc_flush` and `__yalibc_get`.

Not provided: any locale but "C", and of `fenv.h` any rounding direction but to nearest and any
exception flag (§ The floating-point environment); of POSIX, everything that needs a system no stub
serves (sockets, processes, and of `unistd.h` and `fcntl.h` all but § Descriptors' functions and
`sleep`: § Descriptors lists them; of the clocks, timers — `timer_create` and the rest —,
`clock_settime`, `clock_getcpuclockid` and the thread CPU-time clock; of `sys/stat.h`, all but
`fstat`, `stat` and `lstat`: § File status lists them), the obsolescent `inet_addr` and `inet_ntoa`, `netinet/in.h`'s `IPV6_` socket options,
and `struct tm`'s `tm_gmtoff` and `tm_zone`; `asctime_r` and `ctime_r`, which POSIX.1-2024 removed,
are absent too.

## Testing

The library's tests are in two places. **yalibc's own suite is in yalibc's repository**, under
`libc/tests/` (`libc/tests/README.md`): a C program `tests/<area>/<name>.c` and beside it the exact
stdout it must print (`<name>.out`, or `<name>.int16.out` and `<name>.int32.out` where the widths of
`int` differ), its exit status (`.exit`, 134 for an abort), its stdin (`.in`), its stderr (`.err`,
or `.merged.out` for the two streams interleaved), the streams that are terminals (`.ttys`), the files
its root starts with and ends with (`<name>.files/`, `<name>.after/`), a refusal to compile
(`.nocompile`, or a width's own), its output with a binary32 `double` (`.double32.out`) or a signed
plain `char` (`.signed-char.out`) where it is run that way too, and the calendar time it runs at
(`.time`); the headers at the top of `tests/` (`test.h`, the `*_prelude.h` files) are the programs'
helpers. An area with a `host-links` file (`complex/` and `stdatomic/`, which need what b8cc lacks, `stdinthost/`, `mathhost/`, the
float members at an LP64 host's 64-bit `long`, its `.out` files what Bitty8 prints, and `fenvhost/`,
`fenv/`'s programs over host clang) is yalibc's **host
runner**'s alone (`libc/tests/README.md` § The host runner): host clang compiles it over yalibc's own
headers and members and runs it natively; Bitty8's runner skips it, and `tests_yalibc.sysl`'s
`yalibc_the_host_runner_passes_every_program` runs the host runner and pins its count of programs
(`YALIBC_HOST_PROGRAMS`). Nothing in `tests/` names Bitty8, so another toolchain can run the same suite with a runner
of its own; what is the Bitty8 port's — its stubs, its heap's layout over `_sbrk`, its console, its
sandbox, its headers' values — is in `libc/arch/bitty8/tests/`, in the same format. Expected values
the tests used to compute in sysl — `ctype.h`'s classes, the `rand_r` and `drand48` sequences, the
printf, strtod, `math.h` and transcendental vectors — are computed by yalibc's oracles, the sysl
programs of `libc/tests/gen/`, and committed as `.out` files (`libc/tests/README.md` § The oracles).

Bitty8's runner is `libccheck/…/yalibc_tests.sysl`: the files are read into the test binary while it
is compiled (`embed_dir`, which `libc_sources.sysl` keeps out of the toolchain's own copy of yalibc),
`tests/` and `arch/bitty8/tests/` alone of `arch/`; each program is compiled by `cc` under its own
name and run over the whole of `libc.b8a` in every variant below, each library built once for all of
them, beneath a fresh root holding its `.files/` where it has one, and every program whose stdout,
stderr, status or files differ is named with what it did beside what it was to do, compared as
bytes. The number of programs, of runs and of each kind is pinned (`tests_yalibc.sysl`), so a test that
vanishes from `libc/tests/` fails the suite, as does a file the format does not know, a program with
no `.out` and an expectation with no program.

A program may also name the library builds it runs over (`<name>.build`: `default`, `portable` — the
core's own C in place of every member the port supplies its own way — and `math-small`, the small math
tier), each built once a variant; and a `.double32.out` with no other output marks a program only a
binary32 `double` runs as it means, run that way alone.

What stays in Bitty8, as sysl in `libccheck/`, is what is the toolchain's rather than the library's
output, each test for the reason given:

- **what a program links** — the members, and the bytes a program not using a thing still links:
  `pio_`, `ptime_`, `wide_` and `wio_a_program_links_only_what_it_calls`,
  `pff_a_program_printing_no_float_links_no_float_code`,
  `scn_a_program_reading_no_float_links_no_float_code`, `c99s_a_program_without_tmpfile_links_none_of_it`,
  `posix_a_program_of_none_of_them_links_what_it_did`, `time_only_difftime_links_floating_point`,
  `trnf_float_functions_link_no_double_arithmetic`, `trnf_float_programs_link_no_double_runtime`,
  `d32_a_program_of_doubles_links_no_binary64_code`, `sm_programs_link_none_of_the_exact_cores`,
  `pff_the_portable_core_links_the_formatter_with_any_printf`, and `pff_`, `scn_` and
  `wio_the_units_that_import_…`;
- **sizes, costs and budgets**: `lib_function_sizes_and_the_budgets`,
  `lib_the_peephole_pass_shrinks_the_library`, `assert_cost_per_assertion`, `scn_what_reading_a_value_costs`,
  `stdio_what_writing_an_int_costs`, `trnf_costs_on_the_narrow_helpers`, `jmp_setjmp_and_longjmp_sizes`,
  `d32_sizes_and_costs_against_the_default`, `sm_sizes_and_costs_against_the_exact_tier`;
- **the archive and the library's text**: `lib_archive_has_one_member_per_function`,
  `libc_archive_holds_no_trap`, `libc_trap_scan_finds_the_stubs_traps`,
  `d32_the_library_aliases_its_double_functions` (the `-mdouble=32` library's text),
  `port_a_port_member_takes_the_place_of_the_cores` (how the library is composed);
- **`b8cc`'s output and reading**: `pff_without_the_formatter_a_floating_conversion_is_written_as_it_stands`
  and `scn_without_the_conversions_a_floating_conversion_fails` (each edits the import marking `b8cc`
  emits), `jmp_the_peephole_pass_treats_setjmp_as_any_call`, `wide_wide_literals_round_trip` (`b8cc`'s
  16-bit wide literals), `lib_headers_values_as_this_compiler_reads_them`;
- **the ABI, the link and the emulator**: `libc_exit_hands_the_whole_word_to_the_emulator` (the run's
  whole 16-bit status word), `libc_errno_h_numbers_are_the_abi_table` (`errno.h` held to
  `docs/abi.md`), `lib_malloc_evens_an_odd_heap_start` (where the link puts `__heap_start`),
  `jmp_longjmp_gives_back_y` (Bitty8 assembly, holding `b8cc`'s register convention),
  `lib_localeconv_follows_the_units_char` (it mixes two configurations, a property of `b8cc`'s sysroot);
- **the hosted tests** (`tests_hosted.sysl`), and the runner's own (`yalibc_…`, `tests_yalibc.sysl`).

The tests in `libccheck/` are their own workspace member (module
`sh.sysl.bitty8.libccheck`), apart from the compiler's in `cc/`. They build `libc.b8a` from every
source, link each test program as `crt0.b8o prog.b8o libc.b8a libb8host.b8a libb8rt.b8a`, and run it
hosted through the compiler's harness (`cc/…/harness.sysl`): `expect_run` (and `libc_expect`, which
puts the preludes before the body) compiles the program with `int` 16 and 32 bits, each with the
peephole pass on and off over a library built the same way, and holds every run to the output and
exit status the test writes down; `expect_files` does the same for a program run beneath a scratch
root, with its stderr and the files it leaves behind. Where a value differs between the widths of
`int` the test states both (`out32`). **Nothing in the suite runs a host compiler.** An expected value
is one of three things:

- **plainly right** — a value C99 or this document fixes, or one the test computes itself (`ctype.h`'s
  classes from the characters they name, `rand`'s sequence from the generator of § Pseudo-random
  numbers, 2^-1074's 751 digits from 5^1074);
- **this document's** answer, where Bitty8's differs from a host's or C99 leaves it to the library
  (`%p`, `(null)`, a NaN's sign, errno, `abort` not flushing, the heap's layout);
- **captured once** from host clang: a throwaway program built by host clang over the host's C
  library and run, its output pasted into the oracle's tables (`libc/tests/gen/math.sysl`,
  `printf_float.sysl`, `strtod.sysl`), each output as an array of its lines. A test whose value is
  captured is backed by one that checks the
  same functions against digits computed independently (`pff_correctly_rounded_against_exact_digits`,
  `std_correctly_rounded_against_exact_decimals`). A new captured value is made the same way: write
  the program, build it with host clang, run it, paste what it printed.

The transcendental functions are held to fixed vectors of their own (§ Transcendental functions), the
float ones also to vectors of their own methods (§ The float forms): each expected result the
correctly rounded float, from a reference computed once far beyond a float's halfway points. The
programs check themselves and print a report, which yalibc's `transcend/` holds whole (written by
`libc/tests/gen/transcend.sysl`). That a program of float functions links no double arithmetic is
checked on the linked program itself.

The portable core is tested alone as well (§ Porting): the hardest printf and strtod programs, and
yalibc's `arch/bitty8/tests/port/` program running each inner loop against values worked by hand, name
the `portable` build too, and are held to the same expected output over it; `tests_libc_port.sysl`
holds which members the port replaces.

## Porting

yalibc is a portable core and a port for each target. The core is plain C99 and reads nothing of its
target but the headers and the compiler's predefined macros; every port-specific fact reaches it
through one internal header, `__port.h`, and the public header templates' `@NAME@`s.

| Directory | What is in it |
| --- | --- |
| `libc/include/` | the public headers, as templates: a `@NAME@` is written in by the port's sysroot builder (`b8cc --make-sysroot`, `header_values`) — `int`'s width, the types of `size_t`, `intptr_t` and `int16_t`, the limits that go with them, `BUFSIZ`, `FOPEN_MAX`, `FILENAME_MAX`, and `@CONFIG_HEADER@`, the port's configuration header that each written-in header includes |
| `libc/src/<header>/` | `ctype/`, `string/`, `strings/`, `stdlib/`, `stdio/`, `assert/`, `inttypes/`, `math/`, `signal/`, `locale/`, `time/`, `wchar/`, `wctype/`, `uchar/`, `endian/`, `arpa/`, `netinet/`, `libgen/`, `search/`, `fnmatch/`, `regex/`, `unistd/`, `fcntl/`, `sys/` (`sys/stat.h`'s): the functions of that header, one to a file, with the internals only it uses (`stdlib/__heap.h` and strtod's core and loops, `signal/__signal.h`, `time/__time.h` with the calendar's core and the names, `stdio/`'s stream core, formatter and its loops, `math/__math.h` and the transcendental kernels) |
| `libc/src/internal/` | what several headers share: `__fp.h` (a double's and a float's bits, the work area, the structs of the inner loops), `__stdio.h` (the stream flags, the sink, the formatter's hook), `__yalibc_pack.c`, `__yalibc_unpack.c` and `__yalibc_fpwork.c` |
| `libc/arch/bitty8/` | the Bitty8 port: `include/` (`errno.h`, `fcntl.h`, `setjmp.h`, `sys/b8stubs.h`), `src/__port.h`, the assembly members in `src/`, and `src/int32/`, the members a 32-bit `int` needs instead |

A core source includes the public headers as `<…>` and the internal ones by name (`"__fp.h"`,
`"__stdio.h"`, `"__heap.h"`, `"__math.h"`, `"__signal.h"`, `"__time.h"`, `"__port.h"`), found beside it or on the include path, so
a build compiles each source with `libc/src/internal/`, the header's own directory and the port's
`src/` on that path. Every internal name of the core begins `__yalibc_` (`__YALIBC_` for a macro); a
port's own names keep its prefix — Bitty8's are `__b8_` (`__b8_errno`, `__b8_word`, `__b8_abi_int32`).

The core assumes what C99 lets it vary: `char` is 8 bits, an integer is two's complement, `long long`
is 64 bits, `double` is IEEE binary64 and `float` binary32, and a `double`'s bytes lie least
significant first (`__fp.h`'s unions read the sign and exponent from `b[7]`). Plain `char` may be
either (§ Configuration), and `int` 16 or 32 bits.

**What a port supplies.** Newlib's syscall layer is the model:

1. **`__port.h`**, which the core includes and no other header of the port's: the system stubs'
   declarations and `_open`'s `O_` flags, and three macros, `__YALIBC_CONFIG_STREAM_BUFFER` (the bytes of
   stdin's and stdout's static buffers and of a buffer `fopen` takes from `malloc`),
   `__YALIBC_CONFIG_SINK_BUFFER` (the bytes printf gathers before putting them on the stream) and
   `__YALIBC_CYCLES_PER_SECOND` (what `_clock` counts in a second, a multiple of `CLOCKS_PER_SEC`, 1000,
   and at most 18,446,744,073, so that `clock_gettime`'s nanoseconds are exact, § Clocks and sleeping).
   Bitty8's includes `sys/b8stubs.h`, maps the first two onto `b8config.h`'s tunables and gives the
   nominal clock, 300,000 (`bitty8.md` §5, Timing).
2. **The system stubs**: `_read`, `_write`, `_open`, `_close`, `_lseek`, `_isatty`, `_unlink`,
   `_rename`, `_time`, `_clock`, `_exit`, `_abort` and `_sbrk`, as `abi.md` § Stubs describes them — a
   failing stub answers −1 with `errno` set, except `_isatty`, which answers 0, and `_time` and
   `_clock`, which answer all ones (`time` and `clock` then answer −1, and the clocks of § Clocks and
   sleeping EINVAL). Bitty8 supplies them in an archive of
   their own (`libb8host.b8a`, from `sys/hosted/`, or `sys/none/`'s for a sysroot with no host).
   The stream core calls `_write`, `_read`, `_lseek` and `_close` through four pointers,
   `__yalibc_write`, `__yalibc_read`, `__yalibc_lseek` and `__yalibc_close`, each set to its stub statically,
   which the memory streams replace (§ Memory streams); `__port.h`'s `__YALIBC_SYS_INT` and
   `__YALIBC_SYS_UINT` name the stubs' word types, so the core can declare the pointers. `_exit` takes
   an `int`, as POSIX's `unistd.h` declares it, the one stub that is also a POSIX function
   (§ Descriptors).
3. **`errno.h`**: `errno` as a modifiable `int` lvalue the stubs store into, and the `E` numbers the
   stubs answer, among them those the core sets itself: `EBADF`, `EDOM`, `EINVAL`, `EMFILE`,
   `ENOMEM`, `ERANGE` and `ESPIPE`; and **`fcntl.h`**, POSIX's `open` and `creat` with the `O_` flags
   `_open` takes, spelled as `__port.h`'s header spells them (§ Descriptors).
4. **`setjmp.h`, `setjmp` and `longjmp`**, which no C can write.
5. **The header templates' values** and the configuration header `@CONFIG_HEADER@` names (Bitty8's is
   `b8config.h`, § Configuration).
6. **The second names**: the core defines each `math.h` function in its `double` and `float` forms
   and `strtod`; the `long double` forms, `strtold`, `nearbyint`, `nearbyintf` and `nearbyintl`,
   `ldexp`, `ldexpf` and `ldexpl`, and `nexttoward` and `nexttowardl` are the port's, each the function
   it equals where `long double` is `double` (Bitty8 writes each as a member of one jump, `ALIASES`).

**What a port may supply.** A port's member of the same name as one of the core's takes its place:
the build leaves the core's source out (`libc_c_sources`, `libc_port_overrides`). The core's own C
for each is in `libc_replaceable_sources`:

- **`__yalibc_float_hook`**, the pointer through which `__format` reaches the floating formatter. The
  core's is an ordinary reference, so a program that links `__format` links the formatter too. A port
  whose linker has weak imports defines it as a weak reference instead, and has its compiler import
  `__yalibc_format_float` into a unit that may print a floating value; a program printing only integers
  then links none of the formatter (Bitty8's `__yalibc_float_hook.s`, § Floating conversions).
- **`__yalibc_scan_hook`**, the same for the scanf family: the pointer through which `__yalibc_scan`
  reaches `__yalibc_scan_float`, the floating conversions, which a compiler imports into a unit that may
  read a floating value (Bitty8's `__yalibc_scan_hook.s`, § Formatted input). **`__yalibc_wscan_hook`**
  is the same for the wscanf family's `__yalibc_wscan_float`.
- **`__yalibc_wide_hook`** and **`__yalibc_scan_wide_hook`**, the same for the printf family's `%lc` and
  `%ls` (`__yalibc_format_wide`) and the scanf family's `%lc`, `%ls` and `%l[` (`__yalibc_scan_wide`): a
  compiler imports each into a unit that may reach such a conversion, and a program converting no wide
  character links neither (Bitty8's `__yalibc_wide_hook.s` and `__yalibc_scan_wide_hook.s`, § Formatted
  output, § Formatted input). The wide functions call them directly.
- **The inner loops** `__yalibc_halve12` and `__yalibc_quadruple` (the formatter's) and
  `__yalibc_big_mul10`, `__yalibc_big_mul125`, `__yalibc_big_sub` and `__yalibc_big_half` (strtod's), each
  with the contract its C states, over the structs of `__fp.h`. Bitty8's are assembly, because at a
  32-bit `int` the C does every step in 32-bit arithmetic, some five times slower.
- **`__yalibc_wait_until`**, the wait `clock_nanosleep`, `nanosleep` and `sleep` make (§ Clocks and
  sleeping): `int __yalibc_wait_until(clockid_t clock_id, const struct timespec *until)` returns once
  `clock_id`, `CLOCK_REALTIME` or `CLOCK_MONOTONIC`, reads `*until` or later — an absolute time,
  `tv_sec` 0 or more and `tv_nsec` within [0, 1e9), a relative request arriving as the clock's reading
  plus the interval — answering 0, or an error number, which `clock_nanosleep` answers (EINVAL where
  the clock cannot be read). The core's reads `_time` or `_clock` until then, costing the processor
  the whole wait; a port's may be a sleep of its system's or a low-power wait. Bitty8 builds the
  core's (an ordinary member, not in `libc_replaceable_sources`), and a program may define its own,
  which then takes the member's place as any program's definition does.
- **`__yalibc_fstat`**, the status `fstat`, `stat` and `lstat` give (§ File status):
  `int __yalibc_fstat(int fd, struct stat *st)` writes `*st` with the status of the file open at `fd`
  and answers 0, or answers an error number (EBADF for an fd that is not open) with `*st` untouched;
  it may change `errno`, which `fstat` restores on success and sets to the error number on failure.
  The core's learns what `_isatty` and `_lseek` can say — a terminal, a pipe, or a regular file and its
  size, the offset set back — and gives fixed values for the rest; a port whose system keeps its
  files' status supplies its own. Bitty8 builds the core's, as for `__yalibc_wait_until`, and a program
  may define its own.

**Sources built twice.** The formatted functions' cores serve both widths from one text: `__format.c`,
`__yalibc_scan.c` and `__yalibc_scan_float.c` are written over the names `__stdio.h` gives a source built
twice — `__YALIBC_CHAR` (a format's character), `__YALIBC_UCHAR`, `__YALIBC_SINK`, `__YALIBC_SCAN` and the
functions' names — and compiled a second time with `__YALIBC_WIDE_BUILD` defined, into members of their
own: `__yalibc_wformat`, `__yalibc_wscan` and `__yalibc_wscan_float`, the wprintf and wscanf families' cores,
which read a wide format, write wide characters (`struct __yalibc_wsink`, through `fputwc` for a stream)
and read them (`struct __yalibc_wscan`, through `fgetwc` and `ungetwc`). `strftime.c` is built twice the
same way, its second build `wcsftime`, over names of its own (`CHAR`, `T`, `STRFTIME`). Where the builds differ the text
says so under `#ifdef __YALIBC_WIDE_BUILD`: the sink's `put`, the wide build's c and s, which it always
hands to `__yalibc_format_wide`, and the scanf store. The narrow members are compiled as before the wide
build existed, so a program of the narrow functions links none of the wide code. The build names each
second build as a source of its own with its defines (`variant` in `libc_sources.sysl`: the path it is
read from, the member's name, the names defined, as `-D` defines them); a port's build does the same
for these four.

**Showing a port works.** The suite builds the portable library — the core's C for every member a port
may supply, the port giving only what the core cannot (`libc_members(overrides = false)`,
`Library.Portable`) — and runs the printf and strtod programs over it (§ Testing). A new port runs the
same programs over its own members.

**Which files the library is.** The build names every file it reads by its path under `libc/` — each
header, each C source with whether it is binary64-only, the internal headers and the port's members —
in member order, which is not the order of the paths (`libc_include`, `libc_c_sources` and the lists
under it, `LIBC_INTERNAL_HEADERS`, `libc_port_required_paths`, `libc_port_override_paths`); a source
built twice is named once for each member. The bytes
come from `libc/`'s directories read whole while the compiler is compiled (`YALIBC`, an `embed_dir`), a
name with no file panicking with its path. The suite holds every file under them to being read by
some configuration of the library, and read once (`tests_libc_files.sysl`), so a source added to the
tree is listed in the same change.

## Errors

`errno.h`'s `errno` is `__b8_errno`, the word a failing stub stores its error number in (`abi.md`
§ Stubs), so it is a modifiable `int` lvalue, as C99 §7.5 asks, and a stub that succeeds leaves it
alone. `errno.h` is the port's header (§ Porting), since the word and the numbers are the stubs'. Its
`E` macros are exactly the table of `abi.md` § System calls: every name POSIX.1-2024's `<errno.h>`
defines (78), with Linux's numbers. EWOULDBLOCK is EAGAIN's (11) and ENOTSUP EOPNOTSUPP's (95), the
sharing POSIX allows and Linux has; the STREAMS names POSIX.1-2024 dropped (ENODATA, ENOSR, ENOSTR,
ETIME) and EDEADLOCK are not defined. A host's numbers differ (macOS's `ENOTEMPTY` is 66), so the
test holds `errno.h` to that table, read from the document itself, not to host clang, and yalibc's
`tests/posix_errno/` prints each name's value.

`sys/b8stubs.h` declares the stubs and `_open`'s `O_` flags. It is Bitty8's own header rather than
a `unistd.h`, because the stubs are not POSIX's functions: they take the underscore names a target
supplies, `_isatty` answers 0 on failure, and `_sbrk` is the allocator's. POSIX's functions over
them are `unistd.h`'s and `fcntl.h`'s (§ Descriptors), and the one stub POSIX names itself, `_exit`,
both headers declare alike.

`string.h`'s `strerror(n)` answers a message for each number of `errno.h`, in the words of the host C
library (glibc's wording) for the same name — `strerror(ENOENT)` is "No such file or directory" —
and "Unknown error" for any other number, 0, negative ones and 255 and up among them. The messages
are one table of `.rodata` (76 of them, 1830 bytes with the answer for the rest; 541 before the
full POSIX set; only a program calling `strerror`, `strerror_r` or `perror` links them), each after a
byte of its number (every number is below 255), walked from the first. `stdio.h`'s `perror(s)` writes `s`,
a colon and a space — none of them when `s` is null or empty — then `strerror(errno)` and a newline,
on `stderr`. Among the numbers the library's POSIX functions set are EOVERFLOW ("Value too large to
be stored in data type", 75), which `getline` and `getdelim` set for a line longer than `SSIZE_MAX`,
and EAFNOSUPPORT ("Address family not supported by protocol family", 97), which `inet_pton` and
`inet_ntop` set for a family other than AF_INET and AF_INET6 (`abi.md` § System calls).
`strerror_r` writes the same messages into a caller's buffer (§ POSIX strings).

## Streams

`stdio.h`'s streams are C over the stubs: a `FILE` is a slot of one static table, `__yalibc_files`, of
`FOPEN_MAX` (8 by default) slots, the emulator's number of descriptors (`abi.md` § System calls),
since every stream holds one. `stdin`, `stdout` and `stderr` are its first three slots, open on fds
0, 1 and 2 from the start; no `FILE` is ever allocated. `BUFSIZ` is 256 by default, C99's least
(§7.19.2) and the size `setbuf` takes its buffer to be; `FILENAME_MAX` is 128 by default, a path of
127 bytes and its NUL (`abi.md` § The sandbox). All three are the sysroot's (§ Configuration). `EOF` is −1; `_IOFBF`, `_IOLBF` and `_IONBF` are 0, 1 and 2, and `SEEK_SET`,
`SEEK_CUR` and `SEEK_END` 0, 1 and 2.

**`fopen(path, mode)`** takes the first free slot — none is EMFILE, before anything is opened — and
opens the file with `_open` and the permission bits 0666:

| mode | `_open` flags | reads | writes |
| --- | --- | --- | --- |
| `r` | `O_RDONLY` | yes | no |
| `w` | `O_WRONLY \| O_CREAT \| O_TRUNC` | no | yes |
| `a` | `O_WRONLY \| O_CREAT \| O_APPEND` | no | yes, at the end |
| `r+` | `O_RDWR` | yes | yes |
| `w+` | `O_RDWR \| O_CREAT \| O_TRUNC` | yes | yes |
| `a+` | `O_RDWR \| O_CREAT \| O_APPEND` | yes, from the start | yes, at the end |

After the first letter every `b` is ignored, as there is no text translation, and a `+` anywhere
makes the access both ways, so `rb+` and `r+b` are one mode. An `x` adds `O_EXCL` to a mode that
creates (`w`, `a`), so a file already there is EEXIST (C11's exclusive modes, § C11's additions). A mode starting with anything else is
EINVAL. A failing `_open` leaves its own `errno`: ENOENT for a missing file under `r`, and EACCES for
every path when the emulator has no `--root`. **`fclose`** flushes, closes the fd, frees a buffer
`fopen` allocated, and frees the slot, `stdin`'s, `stdout`'s and `stderr`'s included; it answers
`EOF` when the flush or the close fails. **`remove`** and **`rename`** are `_unlink` and `_rename`.

**`freopen(path, mode, f)`** (C99 §7.19.5.4) closes `f` as `fclose` does, ignoring a failure, and
opens `path` as `fopen` would, so `f` itself now reads or writes the file: `fopen` takes the first free
slot, and when one before `f`'s was free too the stream is moved into `f`'s. It answers `f`, or a null
pointer with `fopen`'s error and `f` closed. A reopened `stdin` or `stdout` is a file like any other,
fully buffered. A null `path`, which C99 makes a change of `f`'s mode with the changes allowed left to
the implementation, allows none: it answers a null pointer with EINVAL and leaves `f` open as it was.

**Reading.** `fgetc` answers the next byte as an `unsigned char`, so a byte from 0x80 up is never
`EOF`; `getc` and `getchar` are `fgetc`, each a function and none a macro. At the end of the file the
end-of-file indicator is set and the call answers `EOF`; once it is set nothing more is read until
`clearerr` or `ungetc` clears it (C99 §7.19.7.1). A failed read sets the error indicator. `fgets(s,
n, f)` stores bytes up to and including a newline, at most n − 1 of them, and a NUL; it answers `s`,
or NULL with `s` untouched when the file ends before a byte, or on a failed read; n = 1 stores the
NUL alone and answers `s`, and n ≤ 0 answers NULL. **`gets(s)`** (§7.19.7.7) reads `stdin` as `fgets`
does with no bound — it cannot know `s`'s size — up to a newline, which it reads and does not store; at
the end of the file before a byte it answers NULL with `s` untouched, and on a failed read NULL. `fread` answers the whole elements read; a partial
last one is stored but not counted. **`ungetc`** pushes back one byte, which the next read of any kind
answers first, and clears the end-of-file indicator; a second push before that byte is read, `EOF`
itself, or a stream that cannot read answers `EOF` and pushes nothing.

**Writing.** `fputc` and `putc` answer the byte `(unsigned char)c` written, so `putchar(-1)` is 255,
or `EOF`. `fputs` answers 0 and `puts` — `fputs` and a newline — 0, or `EOF` when a byte cannot be
written. `fwrite` answers its count of elements, fewer only when a write fails. Reading a stream not
open for reading, or writing one not open for writing, sets its error indicator and EBADF and moves
nothing. `fread` and `fwrite` take size × nmemb to fit the address space.

**Orientation** (C99 §7.19.2p4-5). A stream has none until its first operation: a byte one — any
read or write of the functions above, the printf and scanf families' among them — makes it
byte-oriented, and a wide one — `wchar.h`'s `fgetwc`, `fputwc` and the rest, the wprintf and wscanf
families' — wide-oriented. The other kind then fails on it: a wide operation on a byte stream, or a
byte one on a wide stream, answers its failure (`EOF`, `WEOF`, a null pointer or a negative value),
sets the error indicator and EBADF, and moves nothing. `fwide(f, mode)` asks with 0, and with a
positive or a negative mode orients a stream that has none; it never changes an orientation. Only
`freopen` clears one (its `fopen` starts the slot afresh). The two flags are `__YALIBC_BYTE` and
`__YALIBC_WIDE`, which `__yalibc_put` and `__yalibc_in`, the byte paths every byte operation goes through,
test and set; a wide operation clears `__YALIBC_WIDE` while it runs, so those paths serve it, and sets
it again after (`__yalibc_wide`, `__YALIBC_WIDE_END`). A wide stream reads and writes the "C" locale's
UTF-8 a byte at a time through `mbrtowc` and `wcrtomb`, with its own `mbstate_t`, the `state` every
`FILE` holds (3 bytes): a character the buffer cuts, in either direction, is read or written whole,
and one a failed read leaves unfinished waits in the state for the next call. An encoding error — a
byte that cannot begin or continue a character, read and dropped with those before it, the end of the
file inside a character, or a surrogate given to `fputwc` — answers `WEOF`, sets EILSEQ and, as for a
failed read or write, the error indicator. `ungetwc` pushes back one wide character, kept in the
state, which it leaves initial; `fgetws` stores at most n − 1 characters as `fgets` does. U+FFFF,
being `WEOF` where `wint_t` is 16 bits, reads as `WEOF` with neither indicator set.

**Updating.** A `+` stream follows C99 §7.19.5.3p6: between writing and reading it is flushed or
positioned (`fflush`, `fseek`, `fsetpos` or `rewind`), and between reading and writing it is
positioned, unless the read met the end of the file. One turn C99 leaves undefined is defined here,
because it costs nothing: a read after a write flushes the output first, so no `fflush` is needed —
the reading path flushes anyway when a stream turns. The other is not: a write straight after a read
drops the unread input and writes where the fd stands, past the bytes the buffer read ahead, not
where the reads stopped; `fseek(f, 0L, SEEK_CUR)` writes there. Making that turn land where the reads
stopped would put `_lseek` in every program that writes, for a use C99 already spells with `fseek`.
`a+` reads from the start of the file until it is positioned or written, as its fd does; every write
of `a` or `a+` goes to the end, wherever the stream was positioned.

**`fflush(f)`** writes `f`'s waiting output and answers 0, or `EOF` when a write fails; a stream that
is reading keeps its input (C99 leaves it undefined). `fflush(NULL)` flushes every open stream and
answers `EOF` if any flush failed. **`exit`** flushes every open stream and closes its fd, removing a
`tmpfile`'s file (§ Temporary files), then hands
its status to `_exit`, whose whole word is the emulator's outcome (C99 §7.20.4.3); `crt0` calls it
with `main`'s result, so returning from `main` flushes too (`runtime.md` § Start-up). Before the
flushing it calls the functions **`atexit`** registered, the last registered first (§7.20.4.3), so
what they write is flushed with the rest; one registered while they run is called next. `atexit`
takes 32, the least C99 allows (§7.20.4.2), and refuses a 33rd with −1; its table and count are its
own member's, which hands `exit` the loop through the pointer `__yalibc_exit_hook` at the first
registration, so a program that registers nothing carries only `exit`'s test of that pointer.
**`abort`** raises SIGABRT, whose default action calls `_abort` (§ Signals), and **`_Exit`** and
**`_exit`** end the program at once: none of them calls a registered function or flushes, so
buffered output is lost (C99 §7.20.4.4 leaves `_Exit`'s flushing to the implementation). `b8emu`
exits 134 on an abort.

### Positioning

A stream's file position is a byte offset, a `long`, over the stub `_lseek` (`abi.md` § Stubs). There
is no text translation, so every position `ftell` answers is a byte count and `fseek` takes any
offset from any whence (C99 §7.19.9.2 limits a text stream; there is none).

**`ftell(f)`** asks the fd where it stands and corrects for the buffer: a stream that is reading is
behind by the input read ahead and not yet taken, and by one for ungetc's byte (C99 §7.19.7.11p5); a
stream that is writing is ahead by the output waiting in its buffer. An `a` or `a+` stream's waiting
output lands at the end of the file, so its position is the end's plus those bytes, even after an
`fseek` elsewhere (macOS's `ftell` counts them from where the stream was moved). Nothing is flushed. Where the fd cannot seek — the console's are ESPIPE — `ftell` answers −1L with `errno` set;
an `ungetc` at position 0, which C99 leaves indeterminate, answers −1L with EINVAL.

**`fseek(f, offset, whence)`** writes the waiting output first, then moves the fd: `SEEK_CUR` counts
from the position `ftell` answers, read-ahead and ungetc's byte taken off. Once the fd has moved, the
read-ahead and ungetc's byte are dropped and the end-of-file indicator is cleared, so the next read
refills from the new position; the error indicator stays. It answers 0, or −1 with `errno` set: a
failed flush (the error indicator set, as § Buffering says), ESPIPE on the console, EINVAL for a
position below 0 or a whence of none of the three — the last two leave the stream as it was. A
position past the end is allowed, and a write there leaves zeros behind.

**`rewind(f)`** is `(void)fseek(f, 0L, SEEK_SET)` that also clears the error indicator (C99
§7.19.9.5), whether or not the move succeeded. **`fpos_t`** is a `long`, the offset `ftell` answers:
there is no multibyte state for it to hold. `fgetpos` stores `ftell`'s answer and answers 0, or −1
with its `errno`; `fsetpos` is `fseek` from the start.

### Buffering

**Size.** The library's buffers are 128 bytes by default (`__B8_BUF` in `__stdio.h`, the sysroot's
`stream_buffer`, § Configuration), and `fprintf`'s sink on the stack 32 (`sink_buffer`). A `_write` or `_read` is
a TRAP, a fixed cost per call; spread over 128 bytes it is small beside the per-byte work of putting
each byte through the buffer, so a larger buffer would buy little a program could measure. 128 bytes
holds a line of an 80-column console, and keeps the two console buffers to 256 bytes, under 0.4 % of
a 64 KB machine, which every program that writes pays.

**Where.** `stdin`'s and `stdout`'s buffers are static, in the table's member, because every program
that writes uses `stdout`, and `exit`, which every program calls, links the table. `stderr` is
unbuffered: its buffer is one static byte. A file's buffer is `malloc`ed by `fopen` and freed by
`fclose`: a program with no files then pays no RAM for them, and one with files pays 130 bytes (the
buffer and its heap header) for each open one, at most 650 for the five slots left — where static
buffers would cost every program 640 bytes of `.bss` whether it opened a file or not. Only a program
calling `fopen` links `malloc`. When the heap has no room, `fopen` still opens the file, unbuffered.

**Modes.** A stream is fully buffered (output written when the buffer fills), line-buffered (also
after each newline) or unbuffered (each byte written as it is put; its buffer is the one byte
`FILE.one`). `stdout` is line-buffered when `_isatty(1)` says fd 1 is a terminal and fully buffered
otherwise, decided at its first write — a write that leaves `errno` as it found it, though `_isatty`
sets ENOTTY. `stdin` and every file are fully buffered, and `stderr` unbuffered. Before `stdin` is
refilled from fd 0, `stdout` is flushed if it is line-buffered, so a prompt shows before the program
waits; a fully buffered `stdout` is not. A refill is one `_read` of the buffer's size.

**`setvbuf(f, buf, mode, size)`** sets the mode before the stream is used: `_IONBF` is unbuffered and
ignores `buf`; `_IOFBF` and `_IOLBF` use `buf`'s `size` bytes, or with a null `buf` the buffer the
stream has (`stderr`'s is one byte). Waiting output is flushed first, and a `malloc`ed buffer given up
is freed. Any other mode, or a `buf` of 0 bytes, answers nonzero. `setbuf(f, buf)` is `setvbuf` with
`_IOFBF` and `BUFSIZ` bytes, or `_IONBF` when `buf` is null.

**Failures.** When a write of a buffer fails the stream's error indicator is set and the waiting
bytes are dropped. A buffered write that only fills the buffer succeeds; the failure answers at the
flush that meets it — the call that filled the buffer, the newline of a line-buffered stream,
`fflush`, `fclose` — so with fd 1 closed, a fully buffered `putchar` answers its byte and `fflush`
answers `EOF`, as C's buffering implies.

### Temporary files

**`tmpnam(s)`** (C99 §7.19.4.4) answers the names `tmp000` to `tmp999` in turn — `L_tmpnam` is 7 and
`TMP_MAX` 1000 — each one no file held when it was answered: it opens the name for reading, and ENOENT
says it is free, while a file or a directory there is passed over. So every call answers a different
name. Once the `TMP_MAX` names are spent, or when an open answers any other error (EACCES for every
path with no `--root`, `abi.md` § The sandbox), it answers a null pointer with that error in `errno`;
when it finds a name `errno` is as it was. The name is written into `s`, or with a null `s` into a
static array the next call writes over. It makes no file.

**`tmpfile()`** (§7.19.4.3) creates the first name of the same series it can — from where its last call
stopped, round again — with `O_CREAT | O_EXCL`, so the file is never one that was there, then opens it
as `fopen` does with `wb+`. The file is removed when its stream is closed: by `fclose`, by `freopen`,
and by `exit` for one still open; an abnormal end (`abort`, `_Exit`) leaves it. It answers the stream,
or a null pointer with EEXIST when all 1000 names are taken, or with the error of any other refusal
(EACCES with no root, EMFILE). The stream's slot is marked `__YALIBC_TMP` and its file's number kept in
`tmpfile`'s own member, which hands `fclose` and `exit` the removal through the pointer
`__yalibc_close_hook` at its first call, as `atexit` hands `exit` its loop: a program that makes no
temporary file links none of it, and `fclose` and `exit` only test the mark.

### Formatted output

`fprintf` and `vfprintf`, and `printf` and `vprintf` on `stdout`, gather their output in a 32-byte
buffer on their own frame and put it on the stream each time it fills and once at the end, so it
interleaves with every other write to the stream in program order. They answer the number of bytes
produced, or `EOF` when one of them could not be written (C99 §7.19.6.1p14): `vfprintf` clears the
stream's error indicator while it runs, so only its own call's failure counts, then sets it again if
it was set. `sprintf`, `snprintf` and their `v` forms answer the bytes produced — for `snprintf` and
`vsnprintf`, the number that would have been with room enough.

`stdio.h` declares the `v` forms over `__yalibc_va_list`, a `char *` like `stdarg.h`'s `va_list`,
because C99 §7.19.1 forbids `stdio.h` to define `va_list` itself. The family is written in C under
`libc/src/stdio/` — one function to a file, all over one formatting core, `__format.c`, which writes into a
*sink* (`__stdio.h`): a buffer and the room left in it, and for a stream the stream to put a full
buffer on.

The streams sit on five internal members, `__yalibc_files` (the table and the console buffers),
`__yalibc_flush`, `__yalibc_put` (every write, and the buffering modes), `__yalibc_in` and `__yalibc_get` (every
read). The tests hold what is portable — every mode, missing files, reading back, append, truncation,
the counts at the end of a file, `fgets` across the buffer's edge, `ungetc`, the indicators,
`fflush(NULL)`, `exit`'s flush, `remove`, `rename`, `perror` and `strerror` — to what host clang over
the host's C library printed and left behind in a scratch directory, captured once (§ Testing), the
emulator running each with a scratch directory of its own as its root; and what is Bitty8's own — the order stdout's and stderr's bytes
reach the console under each mode, `setvbuf`, `printf`'s negative answer, EMFILE, EACCES with no
root, `abort` — to this section.

### `printf` subset

- **Conversions** `%d %i %u %x %X %o %c %s %p %%`, and the floating ones `%f %F %e %E %g %G %a %A`
  (§ Floating conversions). `%p` is `0x` and exactly four lowercase hex digits (`0x00a0`); `%c`
  writes the low byte of its `int`, a NUL included.
- **Flags** `-`, `+`, space, `#` and `0`, in any order and repeated. `+` and space give a sign to `%d`
  and `%i` only, `+` winning over space. `#` puts `0x` (`0X`) before a nonzero `%x` (`%X`) and makes
  the first digit of `%o` a 0, which `%#.0o` of 0 prints as `0`. `-` beats `0`, and a precision turns
  `0` off for an integer conversion (C99 §7.19.6.1p6).
- **Field width** and **precision**, either of them `*`: a negative `*` width is the `-` flag and its
  magnitude, a negative `*` precision is no precision. The precision is the minimum number of digits
  of an integer conversion — precision 0 prints nothing for the value 0, padding and all — and the
  maximum number of bytes of `%s`, which then reads no further, so an array with no NUL is fine.
- **Length modifiers** `hh` (the argument converted to `signed char` or `unsigned char`), `h`
  (to `short`, which `int` already is), `l` (the argument a `long` or `unsigned long`, four bytes of
  the argument area), and `ll` and `j` (a `long long` or `unsigned long long`, which `intmax_t` and
  `uintmax_t` are, eight bytes), each before `d`, `i`, `u`, `x`, `X` and `o`, with every flag, width
  and precision the conversion takes without it. A signed value is sign-extended to 64 bits and an
  unsigned one zero-extended, so one walk of the digits, in 64-bit division, serves every width; the
  division helpers hand a value that fits 32 bits to `__udiv32` (`runtime.md`).
- **`%lc` and `%ls`** (C99 §7.19.6.1p7-8) write a wide character and a wide string as their
  multibyte characters, as `wcrtomb` makes them: the precision of `%ls` is the most bytes written, never
  part of a character, and the width counts bytes; `%lc` writes its `wint_t` as `%ls` writes a string
  of that one character, so `%lc` of 0 writes nothing. A character `wcrtomb` refuses — a surrogate —
  is an encoding error: nothing more of the conversion is written, `errno` is EILSEQ, and the call
  answers a negative value, the rest of its output written. They are `__yalibc_format_wide`'s, which
  `__format` reaches through `__yalibc_wide_hook` as it reaches the floating formatter (§ Porting): b8cc
  imports it into a unit that may reach one (`cc.md` § The printf family's floating conversions), so a
  program with neither links none of it, nor `wcrtomb`.
- **A null `%s`** is undefined in C; this library writes `(null)`, cut by a precision like any other
  string.
- **Deliberately absent**: `ll`, `j` and `L` before `c` and `s`, and `l`, `ll` and `j` before
  `p`; `L` before anything but a floating conversion, and `h`, `hh`, `ll` and `j` before one; `z` and
  `t`; `%n`, with any modifier. A `%` sequence outside the set — an absent modifier
  or conversion, or a `%` that ends the format — is written as it stands, takes no argument, and is
  counted like any other output.

`snprintf(s, n, …)` and `vsnprintf` follow C99 §7.19.6.5: at most n − 1 bytes are stored, then a
NUL; with n = 0 nothing is stored and `s` may be null, so `snprintf(NULL, 0, …)` measures. `sprintf`
and `vsprintf` take the rest of the address space as their room. The tests hold every conversion,
flag, width, precision and modifier to what the same program built by host clang over the host's C
library printed, captured once (§ Testing), with 16-bit values so either width of `int` prints the
same, and `l` conversions of
`long` values written with an `L` or `UL` suffix or cast, which the host's 64-bit `long` holds
unchanged (`%lx` of `0xDEADBEEFul` prints `deadbeef` on both); `%p`, a null `%s` and
the sequences written as they stand, where the host differs or has no answer, are held to the text
above.

### Formatted input

`fscanf`, `scanf` (on `stdin`), `sscanf` and their `v` forms (C99 §7.19.6.2) are one core,
`__yalibc_scan`, over an input that is a stream, read through its buffer as `fgetc` reads it, or a string,
whose NUL is its end of file. They answer the number of input items assigned, or `EOF` when an input
failure — the end of the input, or a failed read — comes before the first conversion. A conversion
suppressed with `*` is a conversion, `%n` and `%%` are not, so `sscanf("5", "%*d%d", &x)` answers 0
(C99's "before any conversion"; macOS's library answers `EOF`). A matching failure answers the items
assigned before it, 0 included.

- **Directives.** White space in the format reads white space, any amount, none included. An ordinary
  character must be the next one, which otherwise stays unread and ends the call: a matching failure.
  Every conversion but `%c`, `%[` and `%n` skips white space first, `%%` included (§7.19.6.2p8).
- **Conversions.** `%d %i %o %u %x %X` read strtol's subject sequence in base 10, 0 (`0x` sixteen, `0`
  eight, else ten), 8, 10, 16 and 16, a sign included; `%p` the hexadecimal `%p` writes, `0x` optional;
  `%a %A %e %E %f %F %g %G` strtod's (§ strtod): a decimal, a hexadecimal, `inf`, `infinity`, or `nan`
  with an optional `(n-char-sequence)`, in either case. `%c` takes exactly its width of characters, one
  by default, white space included, and stores no null character; `%s` characters up to white space, a
  null character after them; `%[` the characters of its scan list — `^` first takes those not in it, a
  `]` first is a member, a `-` first or last is itself, `a-c` is a range and a range downward holds its
  start alone, bytes comparing as `unsigned char` — and a null character after. `%n` stores the
  characters read so far and reads nothing; `%%` matches a `%`.
- **A field width** bounds the characters an item may take, the white space skipped before it not
  counted; **`*`** reads the item and stores nothing.
- **Length modifiers** `hh h l ll j z t` before `d i o u x X n` store the type they name; `l` before a
  floating conversion stores a double, `L` a long double (a double), none a float. An integer is read
  modulo 2^64, its sign applied last, and stored by its low bytes, so a value outside its type is cut to
  it — `%hhd` of 300 is 44, of −129 127, `%d` of 40000 −25536 beside a 16-bit `int`, `%u` of −1 `UINT_MAX`
  — where C99 leaves it undefined.
- **One character of look-ahead** (§7.19.6.2p9). An input item is the longest sequence that is, or
  begins, a matching sequence, and the one character read past it is pushed back — onto a stream, into
  `ungetc`'s place, which the next read of any kind answers first. Nothing more can be pushed back, so an
  item that only begins a matching sequence is a matching failure, its characters read: a sign alone,
  `0x` with no digit after it (`%x`, `%i`, `%p` and the floating conversions), `.`, `1e`, `1e+`, a word
  cut short (`infin`), `nan(` with no `)`. C99's `100ergs` fails `%f`, `rgs` left to read. `%c` with
  fewer characters than its width before the end is a matching failure as well. macOS's sscanf backs up
  over a string as far as it likes (`0x` under `%x` is 0 there); the tests hold this text.
- **Floating values** are rounded once, as strtod rounds them, by strtod's own core taking the item's
  characters one at a time as they are read (`__yalibc_fpbegin`, `__yalibc_fpdigit` and `__yalibc_fpend` in
  `__yalibc_strtod.c`), so every digit counts however many there are, and `%f` rounds the decimal to a
  float itself, never through a double. Beside a binary32 `double` (`-mdouble=32`) `%lf` and `%Lf` store
  a float.
- **`%lc`, `%ls` and `%l[`** (§7.19.6.2p12) read multibyte characters, gathered a byte at a time as
  `mbrtowc` reads them, and store each as its wide character, `%ls` and `%l[` a null wide character
  after them; the width counts bytes, so `%5lc` of `é€` stores two. A byte no character begins or
  continues, and a character the width or the end of the input cuts, is an encoding error, which is an
  input failure (§7.19.6.2p4) with EILSEQ. They are `__yalibc_scan_wide`'s, reached through
  `__yalibc_scan_wide_hook`, which b8cc imports for a unit that may reach one; without it they are matching
  failures.
- **Absent**: `L` before an integer
  conversion stores a `long long`. A scan list with no closing `]`, or a conversion outside the set, is
  a matching failure (C99 leaves both undefined).

**What a program pays.** `__yalibc_scan` reaches the floating conversions, `__yalibc_scan_float`, only
through `__yalibc_scan_hook`, a 2-byte assembly member holding `.word __yalibc_scan_float` behind a weak
import, as `__format` reaches printf's (§ Floating conversions; the core's own definition, for a port
without weak imports, is an ordinary reference, § Porting). b8cc imports `__yalibc_scan_float` into a unit
that may reach one (`cc.md` § The printf family's floating conversions), which pulls in strtod's core,
its work area and its rounding. A program reading only integers, strings and scan sets links none of
them, and a floating conversion in it — possible only through a call the compiler did not see — is a
matching failure. The same holds for `%lc`, `%ls` and `%l[`, which pull in `__yalibc_scan_wide` and
`mbrtowc`. With a 16-bit `int`, a program calling `sscanf("-1234", "%d", &a)` links 2615 bytes
of the library's `.text` and runs 2192 instructions; `sscanf("1.25", "%f", &f)` links 10985 (strtod's
core with it) and runs 21229; `scanf("%d", &a)` links 2612. With a 32-bit `int` they are 6066 bytes
and 3674 instructions, 20598 and 32364, and 6063 (`scn_what_reading_a_value_costs` holds each within
about a tenth more).

The tests hold every conversion, modifier, width and failure, and C99's EXAMPLEs 1 to 4, to values
plainly right by C99, the floating ones to the bits of the decimal named; where macOS's library
answers otherwise (the backing up, a suppressed conversion before `EOF`), to this text.

## Floating point

Every floating member works on bits: a double is binary64 and a float binary32 (`abi.md` § Data
types), and `long double` is binary64 too, so each `l` function and `strtold` is its double function
under a second name, an assembly member of one `JMP` (`libc_sources.sysl`'s `ALIASES`), passed and
returned exactly as a double is. Two internal members carry what the exact computations share:
`__yalibc_unpack` writes a finite nonzero double as m · 2^e with m's bit 52 set, a subnormal normalized,
and `__yalibc_pack` rounds an exact value q · 2^e — q a 64-bit integer with any bits below it jammed into
its last — once, to nearest with ties to even, into binary64 or binary32, the subnormals included,
and sets errno by § Range errors. strtod, strtof, fma, sqrt and scalbn end in it, so each rounds once.
The float functions have twins of their own in 32-bit integers, which link nothing of a double:
`__yalibc_unpackf` writes a finite nonzero float as m · 2^e with m's bit 23 set, and `__yalibc_packf`
rounds q · 2^e, q a 32-bit integer, once into binary32 with the same errors; fmaf, sqrtf, scalbnf and
the float functions' scalings end in it (§ The float forms).

### Floating conversions

`%f %F %e %E %g %G %a %A`, with every flag, a width and a precision (or `*` for either), and no length
modifier, `l` (which changes nothing) or `L` (a `long double`), follow C99 §7.19.6.1:

- **e, f and g are exact.** The value's decimal expansion is built in full — every digit of it — and
  rounded once, to nearest with ties to even, at the place the precision names; beyond the digits the
  expansion has, zeros. `%.1074f` of the least subnormal prints all 751 significant digits, `%f` of
  `DBL_MAX` all 309 of its integer, and `%.17g`, `%.40e` and the rest round exactly. A carry through
  nines makes a new digit (`%.2f` of 9.995 is `10.00`, `%g` of 999999.5 is `1e+06`), moving e's exponent
  and g's choice of style, which is made after rounding to the precision's significant digits, as
  §7.19.6.1p8 asks. g drops the fraction's trailing zeros and a bare point unless `#`.
- **a** writes `0xh.hhhp±d` from the bits: a normal value's leading digit is 1, a subnormal is
  normalized to a leading 1 (`0x1p-1074`), zero is `0x0p+0`, and with no precision the digits are
  exact, trailing zeros dropped. A precision rounds to nearest with ties to even, C99's correct
  rounding, the leading digit becoming 2 rather than the exponent moving (`%.0a` of 1.5 is `0x2p+0`,
  of 2.5 `0x1p+1`). macOS rounds a tie toward zero instead (`0x1p+0` for 1.5); the tests hold the ties
  to this text.
- **Infinities and NaNs** are `inf` and `nan` (`INF`, `NAN` for the uppercase conversions), with the
  value's sign and the `+` and space flags as for any value — C99's `[-]inf` and `[-]nan` — and the
  `0` flag padding with spaces. macOS prints a NaN with no sign at all; the tests hold NaNs to this
  text and infinities to what the host printed.

**The algorithm.** A finite value is m · 2^e with m odd. For e ≥ 0 the integer m · 2^e is built in
base-10000 limbs — m by doubling and adding its bits, then times 4 at a time, each limb's carry found by
taking 10000 away at most three times, so no division is made — and written out as decimal digits.
For e < 0, m's digits (one a byte) are divided by 2^12 at a time: each step is 10·r + d, the quotient
digit its top four bits and the remainder its low twelve, all within 16 bits; the remainder ends in
exactly twelve more digits, which the same loop writes after twelve zero digits put after the
number. A quotient digit is never written after the digit it came from, so the work is in place,
and leading zeros move the point. A final division by what is left of 2^-e (1 to 11 bits) finishes it.
The two inner loops — `__yalibc_halve12` and `__yalibc_quadruple` — take a pointer to a struct of
pointers and shorts (`libc/src/internal/__fp.h`). The core has them in C (`libc/src/stdio/`), and the
Bitty8 port supplies them in assembly (§ Porting), so they run alike at either width of `int`; in C, a
32-bit `int` makes every step 32-bit arithmetic, some five times slower.

**Memory.** A double's expansion has at most 767 significant digits (the subnormal just below
`DBL_MIN`), and an integer part at most 309, so the digits fit `__yalibc_fpwork`, a 784-byte array in
`.bss` (a member of its own, shared with strtod and linked only with one of them), with a division's
twelve digits in hand; the limbs lie in its upper half. The formatter's own frame is 88 bytes and its
deepest call, through a division, about 120 bytes of stack below `__format`'s. Its static state is
ten bytes.

**Cost.** Printing an ordinary value takes some 45 000 instructions in the emulator, at either width
of `int`; `DBL_MAX`, the extreme integer, about 700 000; the largest subnormal, the longest
expansion, about 1.2 million.

**What a program pays.** `__format` reaches the formatter only through `__yalibc_float_hook`, which
the Bitty8 port supplies as a 2-byte assembly member holding `.word __yalibc_format_float` behind a
weak import (`object-format.md` § Linking; the core's own definition, for a port without weak
imports, is an ordinary reference, § Porting): the import pulls nothing, and is 0 when no unit of the program imports the formatter. b8cc
writes `.global __yalibc_format_float` into a unit that may reach a floating conversion (`cc.md` § The
printf family's floating conversions), and that import pulls the formatter, `__yalibc_unpack`, the two
loops and the work area. A program printing only integers links none of them — `__format` and the
2-byte word, nothing more — and a floating conversion in such a program, possible only through a call
the compiler did not see (an assembly caller), is written as it stands, as a sequence outside the set
is.

### strtod

`strtod`, `strtof`, `strtold` (strtod) and `atof` (strtod with no end pointer) read C99 §7.20.1.3's
subject sequence: white space, a sign, then a decimal with an optional point and an `e` exponent, a
hexadecimal (`0x`, digits with an optional point, an optional `p` exponent), `inf` or `infinity`, or
`nan` with an optional `(n-char-sequence)` of digits, letters and underscores, each word in either
case. The end pointer goes just past the longest such prefix — `1e+` ends after the `1`, `0x` after the
`0`, `nan(a b)` after `nan` — and to the string itself when there is none (the value then +0). A NaN
is the canonical one, negative after a `-`; its n-char-sequence is read and ignored. macOS reads
`nan(` to the closing parenthesis whatever stands between; the tests hold that to this text.

**Correctly rounded.** A decimal is read as N · 10^d, N the integer of its first 768 significant digits;
a nonzero digit past them becomes a final 1, which leaves every comparison with a double or a halfway
point between two as it was, since each of those has at most 767 significant digits. With d ≥ 0 the
value is the integer N · 5^d · 2^d, whose top 64 bits, the rest jammed into the last, are packed. With
d < 0 it is (N · 2^s / 5^-d) · 2^(d-s): s is chosen so the quotient has 63 or 64 bits, the quotient is
found by long division one bit at a time, and the remainder's being nonzero is jammed below it.
`__yalibc_pack` rounds the result once, so strtof rounds the decimal itself, not a double
(`1.00000005960464477539062500000000001` is 1.0000001f, where through a double it would be 1.0f).
Past `10^310` the value overflows and below `10^-325` it is zero, decided before any arithmetic. A
hexadecimal keeps its first 15 significant digits, 60 bits, jamming the rest.

The two big integers live in `__yalibc_fpwork`, 392 bytes each; their inner loops — times 10 plus a digit,
times 125, subtraction and halving — are the assembly members `__yalibc_big_mul10`, `__yalibc_big_mul125`,
`__yalibc_big_sub` and `__yalibc_big_half`. strtod's frame is 56 bytes, about 80 at its deepest. An ordinary
decimal takes 150 000 to 350 000 instructions; one of 800 digits about 4 million.

The number is taken one character at a time: `__yalibc_fpbegin` starts a decimal or a hexadecimal,
`__yalibc_fpdigit` takes each digit and the point, and `__yalibc_fpend` applies the exponent, the sign and
the rounding (`__yalibc_fpspecial` makes a zero, an infinity or the NaN). strtod is a front over these,
reading the subject sequence from its string; scanf's floating conversions are another, reading from
the stream with one character of look-ahead (§ Formatted input), so both round alike and neither holds
the digits. The state is static: one number at a time.

Overflow answers ±`HUGE_VAL` (±`HUGE_VALF` for strtof) and sets ERANGE; underflow sets ERANGE when the
result is subnormal or zero and not exact (§ Range errors) — C99 leaves whether to the
implementation, and macOS does the same — so `0x1p-1074` and `4.9406564584124654e-324` read the same
double, the first exactly with errno untouched, the second with ERANGE.

### math.h

The functions whose results C99 defines exactly or as correctly rounded, each in its double, `f` and
`l` forms:

| Group | Functions |
| --- | --- |
| rounding | `fabs`, `floor`, `ceil`, `trunc`, `round`, `lround`, `llround`, `rint`, `lrint`, `llrint`, `nearbyint` |
| remainders | `fmod`, `remainder`, `remquo` |
| roots and fused | `sqrt`, `fma` |
| exponents | `frexp`, `ldexp`, `scalbn`, `scalbln`, `ilogb`, `logb`, `modf` |
| signs and neighbours | `copysign`, `nan`, `nextafter`, `nexttoward`, `fdim`, `fmax`, `fmin` |

- **Rounding to integers** works on the bits (`__yalibc_integral`), so it is exact and keeps a zero's
  sign; `rint` and `nearbyint` round to nearest with ties to even, the one mode there is, and are one
  function (neither can raise anything, there being no floating-point environment). The integer
  forms convert the rounded value: out of the type's range the answer is the compiler's conversion's,
  saturated, with ERANGE, and a NaN gives 0 with EDOM.
- **Remainders** find the quotient bit by bit over the exponents' difference on the 53-bit
  significands (`__yalibc_remainder`), so they are exact at any distance; `remainder`'s quotient rounds to
  even, and `remquo` stores the low 15 bits of its magnitude with its sign.
- **sqrt** finds the 55-bit integer root of m · 2^56 two radicand bits at a time with its remainder,
  jams the remainder's being nonzero, and packs. **fma** places the 106-bit product and the addend in
  128 bits with their tops at bit 125, shifts the smaller right with its lost bits jammed, adds or
  subtracts, and packs the top 64 bits once (`__yalibc_fma`). An exact zero sum is +0.
- **The float forms** work on the float's own bits in 32-bit integers, each the double one's method at
  binary32's width, and link nothing of a double: `__yalibc_integralf` rounds to integers,
  `__yalibc_remainderf` finds the quotient on the 24-bit significands, `sqrtf` the 25-bit integer root of
  m · 2^25 or m · 2^26 with its remainder jammed, `frexpf`, `ilogbf`, `logbf` and `scalblnf` read and
  write the fields through `__yalibc_unpackf` and `__yalibc_packf`, and `fdimf`, the sign and the neighbour
  functions work in float. **fmaf** is the one wider: the 48-bit product of the significands and the
  addend's 24 bits meet in a 64-bit integer, tops at bit 61, the smaller shifted right with its lost
  bits jammed, and the top 32 bits, the rest jammed, are packed once — the runtime's 64-bit integer
  multiply and shifts, no double helper. **nexttowardf** takes a `long double`, a binary64: it reads
  y's bits and compares them with x's value written as a binary64's bits, exactly, in 64-bit
  integers, so it calls no double helper either.
- **The implementation's answers**: `nan(tag)` is the canonical quiet NaN whatever the tag;
  `FP_ILOGB0` and `FP_ILOGBNAN` are `INT_MIN`, and `ilogb` of an infinity is `INT_MAX`; `fmax` of two
  zeros is +0 and `fmin` −0; `FP_NAN`, `FP_INFINITE`, `FP_ZERO`, `FP_SUBNORMAL` and `FP_NORMAL` are 0
  to 4.

**The macros.** `HUGE_VAL`, `HUGE_VALF`, `HUGE_VALL` and `INFINITY` are products of constants that
overflow, and `NAN` is `0.0f / 0.0f`, each a constant expression the compiler folds (`cc.md`
§ Floating types). `fpclassify` and `signbit` choose a float's function or a double's by `sizeof`, in
the two arms of a conditional, so a float is classified by its own bits (a subnormal float is a
normal double) and the argument is evaluated once; `isfinite`, `isinf`, `isnan` and `isnormal` are
`fpclassify`'s. `isgreater`, `isgreaterequal`, `isless` and `islessequal` are the relational
operators themselves, which are already false and quiet for a NaN; `islessgreater` and `isunordered`
are functions over `long double`, which every real floating type converts to exactly. `float_t` is
`float` and `double_t` `double` (`FLT_EVAL_METHOD` 0). The transcendental functions follow.

### Transcendental functions

C99 §7.12's remaining functions, each in its double, `f` and `l` forms (the `l` ones aliases, as
above):

| Group | Functions |
| --- | --- |
| exponentials | `exp`, `exp2`, `expm1` |
| logarithms | `log`, `log2`, `log10`, `log1p` |
| powers | `pow`, `cbrt`, `hypot` |
| trigonometric | `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2` |
| hyperbolic | `sinh`, `cosh`, `tanh`, `asinh`, `acosh`, `atanh` |
| error and gamma | `erf`, `erfc`, `lgamma`, `tgamma` |

**The accuracy contract.** A double function's result is within 1 ulp of the exact value — faithfully
rounded: one of the two doubles around it, and the value itself whenever that is a double (so
`log2(2^k)`, `exp2(k)`, `pow(2, k)`, `cbrt(n^3)`, `hypot(3t, 4t)` and `tgamma(n)` to `n = 23` are
exact). The one exception is `lgamma` near its zeros below -2, where the value is far smaller than
the argument: there the error is absolute, under 2^-56. The float functions keep the same contract
with methods of their own, in float arithmetic (§ The float forms). Why not correctly rounded doubles: the hard cases need
intermediate precision far beyond the 2^-60 to 2^-70 the functions carry, at many times the cost, on
a machine where a double multiplication already costs some 4300 instructions; faithful rounding is
what the classic libraries (fdlibm and its descendants) give for most functions, here for every one.
Measured over each function's edges, hard cases and a few thousand random samples against a
correctly rounded reference, the largest error found was 0.72 ulp (`erfc` near 0.58; `tan` 0.68,
`expm1` 0.61, every other under 0.6), and `lgamma` near its zeros 2^-57 absolutely; the suite holds
fixed vectors of these to the contract (yalibc's `tests/transcend/`, written by `tests/gen/transcend.sysl`).

**How.** Every function reduces its argument exactly or far beyond a double's precision,
approximates on a small interval with a polynomial or rational function whose coefficients were
fitted for this library by the Remez algorithm (minimax, relative or absolute as the use needs; each
member states its error), and carries the leading terms as pairs hi + lo, so the one rounding at the
end is the only large one. A product is made exact without fma by splitting each factor into its top
21 bits and the rest (`__yalibc_mul_dd`); a quotient is a pair after one correction (`__yalibc_div_dd`).

- **exp, exp2, expm1** — Tang's table method: x = k · log 2/32 + r, log 2/32 split Cody–Waite style
  so k times its high part is exact, e^r - 1 a minimax polynomial of degree 6 on |r| <= 0.0112, and
  2^(j/32) from a table of 32 pairs (`__yalibc_expk`). exp2 multiplies by log 2 as a pair; an integer x is
  exact. expm1 sums y · 2^n - 1 exactly, so near 0 the result is the polynomial itself.
- **log, log2, log10, log1p** — Tang's method for logarithms: z = x · 2^-m in [0.75, 1.5), c a 13-bit
  reciprocal of z's nearest point 1 + i/64 (49 entries, c = 1 for z near 1), u = z c - 1 exact as a
  pair, log(1 + u) = u - u^2/2 + u^3 P(u) with u^2/2's top exact, and -log c from the table as a
  multiple of 2^-42 plus the rest; the sum keeps 2^-66 of the value (`__yalibc_logk`). log2 and log10
  multiply by 1/log 2 and 1/log 10 as pairs and add m (m · log10 2) last, so log2 of a power of two is
  exact. log1p takes 1 + x as an exact pair.
- **pow** — e^(y · log |x|) with log |x| a pair to 2^-66 and the product a pair, so an error 745 times
  the logarithm's stays below the last bit. Annex F's special cases come first.
- **cbrt** — a polynomial estimate to 2^-19 of the cube root of the significand, cut to 17 bits so its
  cube is exact, and one step of the binomial series on the exact remainder.
- **hypot** — both scaled by a power of two, a^2 + b^2 as a pair, its square root corrected once.
- **sin, cos, tan** — reduction to [-π/4, π/4]: below 2^16 Cody and Waite's, π/2 in four parts (no
  double there lies nearer a multiple of π/2 than 2^-60.5, at 45.553093477052); beyond, Payne and
  Hanek's in integers — a 192-bit window of 2/π's bits (146 bytes of them) times the 53-bit
  significand, exact, with the fraction to 2^-130 — for every finite argument up to `DBL_MAX`. Then
  minimax kernels for sin and cos in r^2 (`__yalibc_sin_k`, `__yalibc_cos_k`), each a pair, and tan their
  quotient as a pair.
- **asin, acos** — x + x^3 P(x^2) to 1/2; beyond, from s = sqrt((1 - |x|)/2) as a pair, π/2 - 2 asin s
  or 2 asin s, the differences from π/2 and π summed exactly.
- **atan, atan2** — atan(c) + atan((t - c)/(1 + t c)) with c the nearest sixteenth (a table of 17
  pairs), the quotient a pair, |u| <= 1/32; past 1, π/2 - atan(1/x) with u formed without 1/x. atan2
  divides the smaller magnitude by the larger as a pair, both scaled first.
- **sinh, cosh, tanh** — minimax polynomials below 0.5 (tanh 0.55); to 22, from e^|x| as a pair with
  e^-|x| a pair too, so sinh's cancellation near 0.5 costs nothing; beyond, e^|x|/2 or ±1.
- **asinh, acosh, atanh** — log(|x| + sqrt(x^2 ± 1)) and log((1 + x)/(1 - x))/2 with every step a pair,
  so the argument of the logarithm near 1 keeps its small part whole.
- **erf, erfc** — below 0.5, (2/√π) x plus a minimax polynomial; beyond, erfc = e^-x^2 f(x)/(x √π) with
  f a degree-16 polynomial about 0.875 to 1.25 and 1 + s F(s) beyond, s = 1/x^2 and F a minimax
  rational function of degrees 7/7 (fitted by the linearized Remez algorithm) on [1.25, 2.5] and
  [2.5, 28], e^-x^2 from the exact pair x^2; erf = 1 - erfc past 0.5, summed exactly.
- **lgamma, tgamma** — between -8 and 8, Γ(x) = Γ(1 + t) times exact factors, with 1/Γ(1 + t) = 1 +
  γ t + c2 t^2 + t^3 Q(t) on |t| <= 1/2 (γ and c2 as pairs: 1/Γ is entire), all as pairs, so lgamma near
  1 and 2 keeps its relative precision; from 8, Stirling's series with its remainder a minimax
  polynomial in 1/x^2, and tgamma = e^lgamma as pairs; below -8, the reflection formula with
  |sin π x| to the last bit (`__yalibc_sinpi`).

**Special values and errors** are Annex F's, through errno (§ Range errors): **EDOM** and a NaN for
log of a negative, log1p below -1, pow of a negative finite x to a finite non-integer, sin, cos and tan
of an infinity, asin and acos past 1, acosh below 1, atanh past 1, and tgamma of a negative integer
or -∞; **ERANGE** for the poles — log, log2 and log10 of ±0, log1p(-1), pow of ±0 to a negative power,
atanh(±1), lgamma of a non-positive integer and tgamma(±0) — for overflow, and for underflow. atan2
of two zeros is Annex F's value with no error (C99 allows a domain error). A NaN operand is no error;
pow(1, y) and pow(x, ±0) are 1 even for a NaN, hypot(±∞, NaN) is +∞, and hypot(x, ±0) is |x|, so two zeros of either sign give +0.

**Cost**, in instructions for one call of the double function at an ordinary argument, at either
width of `int` (within 1%): exp 61 000, exp2 85 000, expm1 66 000, log 86 000, log2 101 000, log10
118 000, log1p 112 000, pow 189 000, cbrt 61 000, hypot 102 000, sin 97 000 (47 000 below π/4, 132 000 at
10^300), cos 82 000, tan 185 000, asin 74 000, acos 143 000, atan 98 000, atan2 146 000, sinh 110 000,
cosh 110 000, tanh 112 000, asinh 217 000, acosh 220 000, atanh 171 000, erf 249 000 (77 000 below
0.5), erfc 258 000, lgamma 367 000 (162 000 from 8), tgamma 249 000 (223 000 from 8). Nearly all of it is the soft-float helpers — a double multiplication some
4300 instructions, a division 6800, an addition 600 — which are assembly already; the one integer
loop, Payne–Hanek's 168 byte products, is some 35 000 of sin(10^300)'s instructions, so no member is
written in assembly. A program calling all 27 functions does not fit the 64 KB machine (some 85 KB).

### The float forms

Every `f` function of `math.h` is its own binary32 implementation, done in float arithmetic and 32-bit
integers (`libc/src/math/`, the cores `__yalibc_…f`, `__yalibc_…f_k` and `__yalibc_…_ff`), so a program that
uses only floats calls no double arithmetic: no double member of yalibc is linked and no linked member
calls a binary64 helper of the runtime (`trnf_float_functions_link_no_double_arithmetic`). The
runtime's float helpers are members of their own over a narrow core of their own (`sfadd`, `sfmul`,
`sfdiv`, `sfcmp`, `sffloat` and `sffix` over `sfcore`, `runtime.md` § Soft float), so such a program
links no binary64 code of the runtime either: no double member and no double symbol in its link map
(both tests check it; `trnf_float_programs_link_no_double_runtime` also holds a program of the four
operations, comparisons and every integer conversion to 1881 bytes of soft float, where the members
holding both formats came to 3157). The exact functions are § math.h's; this section is the
transcendental ones. Their sources write the constants of float arithmetic as float constants
(`0.5f`, `2.0f`); an integer constant would do as well, since the compiler converts an arithmetic
constant to its floating type itself and calls no conversion helper for it (`cc.md` § Floating
types, Conversions) — before it did, a `2` multiplying a float was a call of `__floatsisf` at run
time, and the double sources' integer constants were calls of `__floatsidf` until then: converting
them at compile time took 2553 bytes off the default library, from 46 members (§ Size budget).

**The contract** is the double functions': a result within 1 ulp of the exact value, and the value
itself whenever that is a float (`log2f(2^k)`, `exp2f(k)`, `powf(2, k)`, `powf(3, 2)`, `cbrtf(n^3)`,
`hypotf(3t, 4t)`, `tgammaf(n)` to `n = 14`, the last factorial that is a float). The exception is again
`lgammaf` near its zeros below -2: there the error is absolute, under 2^-28. Measured once over
every float argument — and 20 million pairs each for `powf`, `atan2f` and `hypotf` — against a
reference far more precise than a float's halfway points, the largest errors were, in ulps:

| function | max | function | max | function | max |
| --- | --- | --- | --- | --- | --- |
| `expf` | 0.622 | `sinf` | 0.788 | `sinhf` | 0.686 |
| `exp2f` | 0.736 | `cosf` | 0.779 | `coshf` | 0.659 |
| `expm1f` | 0.862 | `tanf` | 0.584 | `tanhf` | 0.621 |
| `logf` | 0.500 | `asinf` | 0.656 | `asinhf` | 0.516 |
| `log2f` | 0.500 | `acosf` | 0.638 | `acoshf` | 0.516 |
| `log10f` | 0.500 | `atanf` | 0.560 | `atanhf` | 0.500 |
| `log1pf` | 0.500 | `atan2f` | 0.554 | `erff` | 0.686 |
| `powf` | 0.634 | `cbrtf` | 0.516 | `erfcf` | 0.788 |
| `hypotf` | 0.500 | `sqrtf` | 0.500 | `lgammaf` | 0.750 |
| | | | | `tgammaf` | 0.859 |

and no result that is a float came out as any other; `lgammaf` near its zeros, 2^-28.3 absolutely.
The suite holds fixed vectors of each function's switch points, hard cases, worst arguments and a
sample to the contract (yalibc's `tests/transcend/trnf_*`, from `tests/gen/transcend.sysl`'s `tvf_` tables).

**How.** A value carried beyond a float's 24 bits is a pair hi + lo of floats. A product is made exact
by splitting each factor into its top 12 bits and the rest, every partial product then exact
(`__yalibc_mul_ff`, six multiplications); a quotient is a pair after one correction by the exact
remainder (`__yalibc_div_ff`), and a square root likewise from `sqrtf`'s correctly rounded root
(`__yalibc_sqrt_ff`). Every coefficient below was fitted for this library by the Remez algorithm, in
high precision, each member stating its error; none is copied.

- **expf, exp2f, expm1f** — Tang's method at an eighth: x = k · log 2/8 + r, log 2/8 in a 12-bit part
  and the rest, so k times the first and its difference from x are exact; e^r - 1 = r + r^2 (1/2 +
  r (c3 + r c4)) on |r| <= 0.0435 (2^-32.3), and 2^(j/8) from a table of 8 pairs, 64 bytes
  (`__yalibc_expf_k`). exp2f multiplies by log 2 as a pair, x split to 12 bits; an integer x is exact.
  expm1f below log 2/2 is x + x^2/2 + x^3 Q(x) (degree 4, 2^-29.7), beyond y · 2^n - 1 summed exactly.
  The result is scaled by 2^n and rounded once by `__yalibc_scaledf` through `__yalibc_packf`, the pair's
  remainder deciding a rounding into the subnormals.
- **logf, log2f, log10f, log1pf** — Tang's method: z = x · 2^-m in [0.75, 1.5), c = C/128 an 8-bit
  reciprocal of the nearest 32nd (25 entries, c = 1 near 1), u = z c - 1 found exactly as the 32-bit
  integer product of z's significand and C, split into a float and the float of the rest; log(1 + u)
  = u - u^2/2 + u^3 Q(u) with u^2/2's leading part exact (Q degree 3, 2^-37.5 of the logarithm), and
  -log c from a table of pairs; the sum keeps some 2^-36 of the value (`__yalibc_logf_k`, 225 bytes of
  table). log2f and log10f multiply by 1/log 2 and 1/log 10 as pairs, so log2f of a power of two is
  exact; log1pf takes 1 + x as an exact pair.
- **powf** — e^(y log |x|) with log |x| a pair and the product a pair, its leading part exact, so an
  error up to 104 times the logarithm's stays far below the result's last bit; x = ±2^k with k y an
  integer is 2^(k y) exactly. Annex F's special cases come first, as pow's.
- **cbrtf** — a quadratic estimate of the cube root of m in [1, 2) (2^-10.6), times 2^(r/3), rounded
  to 8 bits so its cube and the remainder are exact; then the binomial series of (1 + e)^(1/3) to e^3.
- **hypotf** — both scaled so the larger is in [1, 2), a^2 + b^2 an exact pair, its correctly rounded
  root corrected once by the remainder; exact when the remainder is 0.
- **sinf, cosf, tanf** — every argument past π/4 is reduced by Payne and Hanek's method in bytes
  (`__yalibc_rem_pio2f`): the 24-bit significand times a 104-bit window of 2/π's first 200 bits (25 bytes),
  starting at the byte that holds the bit worth 2^1 against it, 39 byte products, the quadrant and 64
  bits of fraction, rounded to the nearest integer and made a pair times π/2. No float lies nearer a
  multiple of π/2 than 2^-29.2 (0x1.f37c8ap+95, found by a search over every float), so the fraction
  keeps at least 34 bits of r. Then sin r = r + r^3 S(r^2) (degree 3, 2^-29.3) and cos r = 1 - r^2/2 +
  r^4 C(r^2) with the half square of r's top 12 bits exact (degree 2, 2^-31.6) (`__yalibc_sinf_k`,
  `__yalibc_cosf_k`); tanf divides the pairs, and past π/8 takes tan(±π/4 + s) = (±1 + t)/(1 ∓ t), t =
  tan s, so the sine's correction stays small.
- **asinf, acosf** — x + x^3 P(x^2) to 1/2 (degree 5, 2^-29.4, `__yalibc_asinf_k`); beyond, from
  s = sqrt((1 - |x|)/2) as a pair, π/2 - 2 asin s, 2 asin s or π - 2 asin s, summed exactly.
- **atanf, atan2f** — atan(a/b) = atan c + atan u with c the nearest of 0, 1/2, 1, 2 and ∞, chosen by
  comparing a with b times the tangents of the midpoints, and u = (a - c b)/(b + c a), numerator and
  denominator exact pairs, so |u| <= 0.2361 and no quotient a/b is ever rounded alone; atan u = u +
  u^3 A(u^2) (degree 3, 2^-30.4) and atan c from 5 pairs (`__yalibc_atanf_k`). atan2f scales its two
  magnitudes and takes π - θ for a negative x as pairs.
- **sinhf, coshf, tanhf** — sinhf below 0.5 is x + x^3 S(x^2) (degree 2, 2^-32.8); to 10.5,
  e^a/2 ± e^-a/2 with e^a a pair and e^-a = 1/e^a a pair too (`__yalibc_ehalff`), beyond e^a/2 scaled
  once; tanhf below 0.25 is x + x^3 T(x^2) (degree 3, 2^-31.4), to 9.1 1 - 2/(e^2a + 1) as pairs, beyond
  ±1.
- **asinhf, acoshf, atanhf** — log(a + sqrt(a^2 ± 1)) with every step a pair, from 2^-12 up, so no
  polynomial is needed: the logarithm of the pair keeps the small part whole (`__yalibc_log_rootf`); past
  2^12, log a + log 2. atanhf is log((1 + a)/(1 - a))/2 with the quotient a pair.
- **erff, erfcf** — below 0.5, x + x R(x^2) (degree 5, 2^-30.1, `__yalibc_erff_k`); from 0.5,
  erfc = e^-x^2 g(x) with x^2 an exact pair and g = t Q(t), t = 1/(1 + x/2) a pair and Q of degree 10
  in t - 31/64, one fit over [0.5, 10.1] (2^-32.7); Q being the bulk of the value, its last three
  steps of Horner's rule are pairs, the coefficients there pairs too (`__yalibc_erfcf_k`). erff is
  1 - erfc to 4, ±1 beyond; erfcf is 2 - erfc |x| for a negative x.
- **lgammaf, tgammaf** — 1/Γ(1 + t) = 1 + t (γ + t (c2 + t P(t))) on |t| <= 1/2, P of degree 7
  (2^-31.7), γ and c2 pairs and the last four steps of Horner's rule pairs (`__yalibc_rgamf`); between -8
  and 8, Γ(x) from it and the exact factors x + j as pairs and one quotient (`__yalibc_gammaf_small`);
  lgammaf near 1 and 2 takes the logarithms of 1/Γ(1 + t) and of 1 + t, each 1 plus a small part kept
  whole. From 8, Stirling's series with its remainder S(1/x^2)/x (degree 2, 2^-36.8 absolutely) as
  pairs (`__yalibc_lgammaf_big`), and tgammaf = e^lgamma; below -8, the reflection formula, |sin π x|
  from the kernels at the exact fraction (`__yalibc_lgammaf_neg`).

**Special values and errors** are the double functions' (§ Transcendental functions, § Range errors),
with one difference: e^+∞ is +∞ with no error (Annex F), from expf and expm1f alike. A tiny result
sets ERANGE but where it is exact — exp2f of an integer, powf of ±2^k to a power making k y an integer
— and hypotf only when the remainder of its root is not 0.

**Cost.** A float multiplication takes some 450 instructions, an addition 200, a division 690, on
the runtime's narrow float helpers (`runtime.md` § Soft float); a double multiplication takes 4300.
The table is one call at the argument shown, at a 16-bit `int` with the peephole pass, on the current
runtime, in instructions, and the bytes of yalibc's `.text` the call adds to a program; in parentheses
the same call made through the double function and narrowed (`(float)sin(a)`), measured the same way
(`trnf_costs_on_the_narrow_helpers` prints every row and holds each float form to be cheaper).

| function | instructions | bytes | function | instructions | bytes |
| --- | --- | --- | --- | --- | --- |
| `expf(0.75)` | 7290 (60 388) | 1689 (3944) | `asinf(0.75)` | 20 703 (129 552) | 2716 (5422) |
| `exp2f(0.75)` | 6322 (57 895) | 2089 (4658) | `acosf(0.75)` | 19 158 (124 953) | 2785 (5661) |
| `expm1f(0.75)` | 8238 (64 866) | 2217 (1979) | `atanf(0.75)` | 17 225 (34 931) | 2173 (4117) |
| `logf(2.5)` | 11 045 (85 995) | 1728 (2797) | `atan2f(2.5, 0.75)` | 18 667 (126 969) | 2955 (6789) |
| `log2f(2.5)` | 15 780 (100 493) | 2111 (3148) | `sinhf(0.75)` | 17 292 (107 773) | 2989 (5447) |
| `log10f(2.5)` | 15 979 (116 101) | 2111 (3259) | `coshf(0.75)` | 17 159 (107 425) | 2700 (5720) |
| `log1pf(0.75)` | 12 118 (87 559) | 1987 (3231) | `tanhf(0.75)` | 17 810 (106 808) | 2042 (3558) |
| `powf(2.5, 0.75)` | 22 103 (161 593) | 4911 (8670) | `asinhf(0.75)` | 22 138 (82 274) | 4313 (8481) |
| `cbrtf(2.5)` | 7452 (60 912) | 722 (1234) | `acoshf(2.5)` | 33 310 (183 737) | 4173 (8298) |
| `hypotf(2.5, 0.75)` | 19 805 (67 330) | 3118 (6164) | `atanhf(0.75)` | 19 038 (115 118) | 2966 (4694) |
| `sinf(0.5)` | 4551 (36 719) | 2683 (5390) | `erff(0.75)` | 48 391 (232 163) | 4130 (6852) |
| `sinf(2.5)` | 18 519 (78 807) | 2683 (5390) | `erfcf(2.5)` | 46 796 (236 797) | 4265 (7476) |
| `sinf(10^30)` | 20 356 (117 856) | 2683 (5390) | `lgammaf(2.5)` | 52 403 (280 278) | 9643 (14 254) |
| `cosf(2.5)` | 20 364 (93 517) | 2567 (5280) | `lgammaf(10)` | 23 198 (158 659) | 9643 (14 254) |
| `tanf(0.75)` | 35 416 (115 881) | 3937 (6060) | `tgammaf(2.5)` | 37 948 (173 668) | 9179 (15 137) |
| | | | `tgammaf(10)` | 30 071 (219 095) | 9179 (15 137) |

At a 32-bit `int` the instructions are within a few percent of these and the bytes some 30% more.
The exact functions, measured the same way: `floorf(2.5)` 256 instructions (994) and 669 bytes
(1252), `fmodf(2.5, 0.75)` 1415 (4357) and 1680 bytes (3503), `sqrtf(2.5)` 7049 (22 902) and 1283
bytes (3400), `fmaf(2.5, 0.75, 2.5)` 6699 (14 709) and 2358 bytes (6397). None of the float forms calls
a double helper — the conversions, the double compare, double multiplication or division — which every
one of them linked before they were written in float arithmetic.

### The 32-bit double

`b8cc --make-sysroot -mdouble=32` builds the library for a binary32 `double` and `long double`
(`cc.md` § The 32-bit double, `abi.md` § The 32-bit double): its own sysroot, from the same sources,
which `b8config.h` refuses a unit compiled for the other `double` and whose member `__b8_double32.s`
defines the symbol every `-mdouble=32` unit imports. It composes with `-mint32`. Programs that matter
for size — a `printf("%f")`, an `atof`, a `sin` — then link no binary64 code at all: no double member
of yalibc, no `df*` or `sfdf` member of the runtime, no binary64 entry point in the link map
(`d32_a_program_of_doubles_links_no_binary64_code`).

- **math.h.** No double function or core is compiled (each source marked binary64 in
  `libc_sources.sysl` is left out). Each double function is its float one under a second name, a
  one-instruction jump as `ALIASES` writes the long double forms (`sin` is `sinf`, `modf` is `modff`),
  each `l` function too (`sinl` is `sinf`), and `nexttowardf`, `nexttoward`, `ldexp`, `nearbyint` and the
  classification cores `__yalibc_fpclassify` and `__yalibc_signbit` likewise (`double32_aliases`). A double
  function therefore answers exactly what the float one does, bits and errno
  (`d32_transcendental_functions_are_their_float_ones`, `d32_exact_functions_are_their_float_ones`).
  `HUGE_VAL` and `HUGE_VALL` are binary32's infinity; `double_t` is the four-byte `double`, and
  `FLT_EVAL_METHOD` stays 0; `float.h`'s `DBL_` and `LDBL_` values are `FLT_`'s, from the predefined
  macros.
- **printf.** The floating conversions read a four-byte argument and expand a binary32 exactly, the
  same code as § Floating conversions configured by `__SIZEOF_DOUBLE__`: the significand is 32 bits,
  `%a` writes the 23 fraction bits and a zero as six hexadecimal digits (as a float widened to a double
  prints), and `__yalibc_fpwork` is 128 bytes instead of 784 — at most 112 significant digits
  (2^-149 · (2^23 - 1)) and twelve in hand, the limbs past an integer's 39 digits. The weak hook is
  unchanged, so a program printing no floating value links none of it. Every binary32 edge prints as
  under the default (`d32_printf_binary32_edges` runs one program both ways against host printf).
- **strtod.** `strtod` and `strtold` are `strtof`; `atof` is its own member calling strtod. The core
  keeps 120 significant digits (a float or a halfway point between two has at most 113), gathers a
  32-bit significand — the quotient's 31 or 32 bits, eight hexadecimal digits — and rounds it once
  with `__yalibc_packf`, so the decimal conversion does no 64-bit arithmetic; the subject sequence is
  C99's as before (`d32_strtod_reads_binary32`, `d32_strtod_past_the_digits_it_keeps`).
- **Everything else** compiles at four bytes as it is; nothing outside math.h and the conversions read a
  double's bytes. `__yalibc_unpack` and `__yalibc_pack`, binary64's, are left out.

**Sizes and costs**, the default against `-mdouble=32`, at a 16-bit `int` with the peephole pass: what
a program calling the one thing links of `libc.b8a` and `libb8rt.b8a` (code, read-only and initialized
data; `.bss` apart), and the instructions of the call (`d32_sizes_and_costs_against_the_default`, which
holds each within its budget):

| call | bytes | `.bss` | instructions |
| --- | --- | --- | --- |
| `printf("%f\n", 3.14159)` | 8015 → 6898 | 1059 → 403 | 32 684 → 10 196 |
| `strtod("3.14159")` | 7301 → 6006 | 1077 → 417 | 26 013 → 10 183 |
| `sin(2.5)` | 9210 → 5194 | 261 → 261 | 78 415 → 18 520 |
| `exp(0.75)` | 7931 → 3793 | 261 → 261 | 59 994 → 7291 |
| `pow(2.5, 0.75)` | 14 584 → 8169 | 261 → 261 | 160 987 → 22 104 |

printf's own floating members (`printf`, `vfprintf`, `__format`, the formatter and its loops) are 6245
bytes and 5145; strtod's (with its packing and big-integer loops) 6011 and 4733. The whole library's
`.text` is 141 419 bytes by default and 77 115 under `-mdouble=32`; with `-mint32`, 190 200 and 117 472.
Budgets: printf("%f") within 8192 bytes, strtod 7680, sin 5888, exp 4480, pow 9600, the library within
90 112.

### The small math tier

`b8cc --make-sysroot -mmath=small` (`math = small`) builds the library with a second, smaller form of
the 27 double transcendental functions, for a program that keeps binary64 doubles but cannot spend
seven kilobytes on a sine: a program calling `sin` links 3600 bytes of yalibc's `.text` where the exact
tier's (§ Transcendental functions) links 7061, and the 27 functions with their cores come to 38 837
bytes of `.text` against 63 139. Units are compiled with `-mmath=small` too (`cc.md` § The driver): the
option predefines `__B8_MATH_SMALL__`, which the tier's `b8config.h` requires, and imports
`__b8_math_small`, which only the tier's library defines (its member `libc/arch/bitty8/src/mathsmall/
__b8_math_small.s`), so a program never gets the other tier by mistake (§ Configuration). It composes
with `-mint32`; under `-mdouble=32` it is accepted and changes nothing, every double function being
its float one already, which is smaller still. The exact tier stays the default, and its sysroots are
byte for byte what they were before the tier existed.

The tier's sources are `libc/src/math/small/`: a member for each function, named as the exact tier's
(`sin.c` is `sin`), and cores named `__yalibc_small_…`; Horner's rule (`__yalibc_poly`), the exact scaling
(`__yalibc_scale2`), the tiny result (`__yalibc_tiny`) and `cbrt`, which use no pair, are both tiers'
members. Nothing else of the library changes, the float forms included.

**The contract.** A result within **2 ulps** of the exact value — **4** for `erfc` and `lgamma`, **2.5**
for `tgamma` — and the value itself where the exact tier gives it exactly: `log2(2^k)`, `exp2(k)` and
`pow(2, k)` (with no ERANGE for an exact subnormal), `pow(k, n)` while it is a double, `cbrt(n^3)`,
`hypot(3t, 4t)`, `tgamma(n)` to `n = 23`, `log 1`, `exp ±0`, `acosh 1` and `lgamma` of 1 and 2.
`lgamma` near its zeros below -2 is held absolutely, under 2^-48 between -8 and -2 and under |x| ·
2^-50 below. The special values and errno are the exact tier's, every one (§ Transcendental
functions, § Range errors): sin, cos and tan of every finite x, to ±DBL_MAX, are real results within
the contract, and only the infinities are a NaN with EDOM.

Measured once with the tier's C built on the host (whose IEEE arithmetic gives the emulator's bits —
the suite's runs agree) over 40 000 arguments a function from a fixed seed, across each function's
domain and around its switches, and 100 000 more where the error is largest, against a decimal
reference carried to 60 digits, the largest errors were, in ulps (for sin, cos and tan, the larger of
that and the large arguments' own measure, 1.3 million x from 2^20 to DBL_MAX, uniform in exponent,
and the 40 doubles nearest a multiple of π/2, against a reference reducing by π to 2600 bits: 0.849,
0.865, 1.208 there; for tgamma, the measure below):

| function | max | function | max | function | max |
| --- | --- | --- | --- | --- | --- |
| `exp` | 0.910 | `sin` | 0.849 | `sinh` | 1.416 |
| `exp2` | 0.947 | `cos` | 0.865 | `cosh` | 1.294 |
| `expm1` | 1.855 | `tan` | 1.208 | `tanh` | 1.427 |
| `log` | 0.837 | `asin` | 0.606 | `asinh` | 1.457 |
| `log2` | 0.942 | `acos` | 0.758 | `acosh` | 1.856 |
| `log10` | 0.889 | `atan` | 1.497 | `atanh` | 1.483 |
| `log1p` | 0.827 | `atan2` | 1.557 | `erf` | 1.142 |
| `pow` | 0.950 | `cbrt` | 0.500 | `erfc` | 3.727 |
| `hypot` | 1.110 | | | `lgamma` | 2.813 |
| | | | | `tgamma` | 1.798 |

`tgamma` was measured on its own over 1 286 678 arguments — 43 000 from each of sixteen ranges over
three seeds, 15 000 about each of its switches at ±0.5, ±1.5 and ±2.5 and 10 000 about ±3, and 340 000
more below -3 — against a
reference of this library's own: Stirling's series past 40 with exact Bernoulli numbers, and the exact
recurrence down to x, to 80 digits. By range, in ulps, before its products were carried as pairs (its
largest, 4.162 at -2.5051826162660915, past the 4 the contract then was) and since:

| x | before | since | x | before | since |
| --- | --- | --- | --- | --- | --- |
| 2^-54 to 2^-10 | 2.279 | 0.500 | -2^-10 to -2^-54 | 1.860 | 0.500 |
| 2^-10 to 0.5 | 2.321 | 0.691 | -0.5 to -2^-10 | 2.778 | 0.928 |
| 0.5 to 1.5 | 2.191 | 0.951 | -1.5 to -0.5 | 2.765 | 0.805 |
| 1.5 to 2.5 | 2.271 | 0.933 | -2.5 to -1.5 | 3.576 | 0.974 |
| 2.5 to 3 | 2.145 | 0.819 | -3 to -2.5 | 4.162 | 0.696 |
| 3 to 10 | 0.917 | 0.917 | -10 to -3 | 3.574 | 1.798 |
| 10 to 171.7 | 0.927 | 0.927 | -171 to -10 | 3.757 | 1.679 |
| | | | -190 to -171 | 2.866 | 1.191 |
| | | | within 2^-10 of -n, below -1 | 3.367 | 1.597 |

What is left below -3 is the sine's last rounding and that of e^r - 1 in Γ(-x) = (1 + e) 2^n, each
relative and so up to twice as many ulps of a result whose significand lies near 2 as of one near 1:
the contract is 2.5, not 2, for that.

The suite holds fixed vectors — the exact tier's own edges and hard cases, the tier's switch points
and a sample from a fixed seed, 2292 in all — to the contract (`libc/tests/gen/small.sysl`, which
writes yalibc's `tests/small/`); sin,
cos and tan's include the large arguments: the twelve doubles nearest a multiple of π/2 (found by the
continued fractions of 2^e · 2/π for every exponent; 6381956970095103 · 2^797, within 2^-60.9 of one,
is the nearest of all binary64), the edges of the two reductions and of the range, and a sample across
every exponent. tgamma's include the arguments where it erred most before and since, and four from
each of its sixteen ranges; each must lie within 2 of the correctly rounded value, which no result
more than 2.5 ulps from the exact one can.

**How.** Plain binary64 arithmetic: each function reduces its argument, evaluates a short polynomial
whose coefficients were fitted for this library by the Remez algorithm in high precision (each member
states its error; none is copied), and rounds a sum whose last term is far smaller than the first, so
the last rounding is the large one. No table but pow's sixteen entries and the bytes of 2/π that
large trigonometric arguments need, no pair arithmetic but where the exponent of an exponential must
be exact to 2^-65, in the trigonometric reductions' remainder, and in tgamma's products and quotient.

- **exp, exp2, expm1** — x = n log 2 + r, log 2 in two parts (42 bits, so n times it and x less it are
  exact), |r| <= 0.347, e^r - 1 = r + r^2 P(r) of degree 10 (2^-58.6, `__yalibc_small_em1`,
  `__yalibc_small_expk`); scaled once by `__yalibc_small_scaled`, which rounds a subnormal result by one
  multiplication from an exact one. exp2 takes the integer part apart; expm1 sums (2^n - 1) + 2^n e.
- **log, log2, log10, log1p** — z = x 2^-m in [√½, √2), f = z - 1 exact, s = f/(2 + f), log(1 + f) =
  f - s (f - s^2 W(s^2)) with W of degree 6 (2^-59.3, `__yalibc_small_logk`), subtracted last with the
  caller's small terms. log2 and log10 multiply by 1/log 2 or 1/log 10 split at 21 bits, so the first
  product is exact; log1p takes the rounding of 1 + x in as e/u.
- **pow** — e^(y log |x|) with y log x a pair (`__yalibc_small_ylogx`): Tang's method with sixteen 21-bit
  reciprocals and their logarithms as pairs, u = z c - 1 exact from z's 21-bit split, log(1 + u) with
  its leading terms exact and P of degree 8, the sum carried to 2^-65 and multiplied by y split; then
  `__yalibc_small_expk` of the pair. A power of two to an integer power comes out exact because the pair
  then lies within 2^-55 of n log 2.
- **sin, cos, tan** — Cody and Waite's reduction below 2^20 · π/2 with π/2 in four parts, three of 33
  bits, so q times each and x less the first are exact and the rest is kept as a pair
  (`__yalibc_small_rem_pio2`). From the bound on, Payne and Hanek's method in bytes
  (`__yalibc_small_rem_big`, 1030 bytes of code and 162 of tables): x = m 2^e with m 2^(e mod 8) eight
  bytes, so 2/π's bytes whose weight makes the product a multiple of 256 are skipped, and the next 25
  of a 145-byte table of 2/π times those eight, modulo 256^25, is x · 2/π mod 256 to 2^-132 — exact
  byte products, one routine for every multiplication; the fraction rounded to the nearest quadrant,
  never under 2^-62, its first 12 bytes from the first nonzero one times π/2 to 2^-88, and the product's
  first 12 bytes, two 48-bit integers each exactly a double, summed into the pair the kernels take
  (2^-86 of r). It is called only past the bound, so a smaller x gives what it gave before, bit for bit;
  sin(1e22) takes 102 649 instructions where sin(2.5) takes 69 211. sin r = r + r^3 S(r^2) (degree 5, 2^-57.7) and cos r = 1 - r^2/2 + r^4
  C(r^2) (degree 5, 2^-63.3), each taking the reduction's remainder; tan r = r + r^3 T(r^2) of degree
  14 (2^-59.9), -1/t in an odd quadrant with one correction.
- **asin, acos** — x + x^3 A(x^2) to 1/2 (degree 12, 2^-59.7); beyond, from s = sqrt((1 - |x|)/2) as
  its top 21 bits and an exact remainder, π/2 - 2 asin s with π/2 - 2f exact.
- **atan, atan2** — atan(n/d) without rounding n/d alone: below tan(π/8) t = n/d, to tan(3π/8) π/4 +
  atan((n - d)/(n + d)), beyond π/2 + atan(-d/n), atan t = t + t^3 T(t^2) of degree 10 (2^-59.3,
  `__yalibc_small_atan`); atan2 passes |y| and |x| themselves, scaled at the extremes.
- **sinh, cosh, tanh** — sinh below 1 a polynomial of degree 6 in x^2 (2^-61.2), tanh below 0.55 one
  of degree 10 (2^-60.4); to 22, (e ∓ 1/e)/2 from e^|x| and E/(E + 2) from E = expm1(2|x|); beyond, e^|x|/2
  scaled once, or ±1.
- **asinh, acosh, atanh** — log1p(a + a^2/(1 + sqrt(1 + a^2))) below 2, log(2a + 1/(a + sqrt(a^2 + 1)))
  to 2^28, log a + log 2 beyond; acosh likewise from t = x - 1; atanh log1p(2a/(1 - a))/2.
- **erf, erfc** — erf below 0.75 x + x E(x^2) (degree 10, 2^-56.1); from 0.75, erfc = e^-x^2 t Q(t -
  0.4) with t = 1/(1 + x/2), Q one polynomial of degree 21 over [0.75, 27.3] (2^-54.2,
  `__yalibc_small_erfc_k`), x^2 an exact pair for the exponential, t's rounding taken in at first order.
- **lgamma, tgamma** — 1/Γ(1 + t) = 1 + t (γ + t P(t)) (degree 15) and 1/Γ(2 + t) = 1 + t V(t) (degree
  16) on |t| <= 1/2 (`__yalibc_small_rgam`): near 1 and 2 lgamma is -log1p of the small part, so it
  keeps its relative precision at the zeros; between them and -8 the few factors x + j; from 3,
  Stirling's series as a pair with its remainder a polynomial of degree 11 in 1/x^2 (2^-59.7 absolutely,
  `__yalibc_small_lgamma_big`), and tgamma its exponential; below, the reflection formula with
  `__yalibc_small_sinpi`, which carries π a as a pair (π's top 21 bits times a's two parts exact, the
  rest some 2^-20 of the product). tgamma below 3 is a quotient of two pairs rounded once: t w with
  w = γ_hi + (γ_lo + t P(t)) is an exact product, 1 + t w a pair, each factor t + j exact and
  multiplied in as a pair, and below -3 |x| · |sin π x| · (1 + e) likewise, with π a pair over it —
  each product split as a_h b_h + (a - a_h) b_h, exact, plus a (b - b_h), rounded at some 2^-73 of the
  whole (a_h, b_h the top 21 bits); the quotient q of the leading parts is corrected once by
  (u - q d)/d, q d again an exact product.

Square roots are `__yalibc_small_sqrt`: three Newton steps from a quadratic, then f + (w - f^2)/(s + f)
with f the estimate's top 21 bits, correctly rounded but in the rarest cases — `sqrt` itself is
integer arithmetic over binary64's packing, 4.6 kilobytes with it.

**Sizes and costs**, at a 16-bit `int` with the peephole pass: what a program calling the one function
links of `libc.b8a` and `libb8rt.b8a` (code, read-only and initialized data), and the instructions of the
call, in the exact tier, the small tier, and under `-mdouble=32` (`sm_sizes_and_costs_against_the_exact_tier`):

| call | exact | small | `-mdouble=32` | instructions, exact → small |
| --- | --- | --- | --- | --- |
| `exp(0.75)` | 7931 | 4653 | 3793 | 59 994 → 75 950 |
| `exp2(0.75)` | 8645 | 4744 | 4193 | 57 499 → 75 564 |
| `expm1(0.75)` | 5714 | 4354 | 4321 | 64 472 → 76 535 |
| `log(2.5)` | 7641 | 4408 | 4434 | 85 601 → 64 080 |
| `log2(2.5)` | 7992 | 4627 | 4817 | 100 097 → 71 873 |
| `log10(2.5)` | 8103 | 4690 | 4817 | 115 707 → 81 416 |
| `log1p(0.75)` | 8075 | 4866 | 4928 | 87 165 → 66 891 |
| `pow(2.5, 0.75)` | 14 584 | 8851 | 8169 | 160 987 → 169 654 |
| `cbrt(2.5)` | 4460 | 4460 | 2855 | 60 516 → 60 516 |
| `hypot(2.5, 0.75)` | 9570 | 5636 | 5462 | 66 726 → 66 763 |
| `sin(2.5)` | 9210 | 6316 | 5194 | 78 415 → 68 846 |
| `sin(1e22)` | 9210 | 6316 | 5194 | 116 736 → 87 074 |
| `cos(2.5)` | 9100 | 6206 | 5078 | 93 125 → 78 205 |
| `tan(0.75)` | 10 270 | 6551 | 6701 | 115 489 → 77 193 |
| `asin(0.75)` | 8932 | 5198 | 5060 | 129 158 → 144 133 |
| `acos(0.75)` | 9171 | 5170 | 5129 | 124 559 → 142 727 |
| `atan(0.75)` | 7856 | 4440 | 4506 | 34 539 → 75 162 |
| `atan2(2.5, 0.75)` | 10 528 | 5830 | 5288 | 126 363 → 74 649 |
| `sinh(0.75)` | 9872 | 5540 | 5346 | 107 381 → 37 002 |
| `cosh(0.75)` | 10 137 | 5152 | 5057 | 107 029 → 87 745 |
| `tanh(0.75)` | 7771 | 5440 | 4399 | 106 416 → 85 944 |
| `asinh(0.75)` | 13 628 | 6734 | 7558 | 81 880 → 80 960 |
| `acosh(2.5)` | 13 445 | 6674 | 7418 | 183 341 → 132 358 |
| `atanh(0.75)` | 9538 | 5599 | 6160 | 114 726 → 81 445 |
| `erf(0.75)` | 11 685 | 6830 | 6543 | 231 769 → 250 710 |
| `erfc(2.5)` | 12 309 | 7507 | 6678 | 236 403 → 249 677 |
| `lgamma(2.5)` | 19 614 | 12 899 | 12 889 | 279 886 → 211 550 |
| `tgamma(2.5)` | 21 315 | 12 738 | 12 489 | 173 274 → 135 889 |

Of those bytes some 3000 to 6000 are the runtime's binary64 helpers; yalibc's own `.text` goes from 5390
to 3089 for sin, 3944 to 1648 for exp and 8670 to 5024 for pow. Of sin's, cos's
and tan's, about 1100 bytes of code (the large-argument reduction and Cody and Waite's test of the
bound), its 162 bytes of tables and the runtime's byte multiplication are what every finite
argument costs: some 1300 bytes a program. The small tier is not faster: its polynomials are longer than
the exact tier's table-driven ones, and on soft float a multiplication costs some 4000 instructions
either way. tgamma's pairs cost some 1500 bytes a program: tgamma's own code, the sine's pair
(`__yalibc_small_sinpi`, which lgamma links too) and 1/Γ's third form (`__yalibc_small_rgam`); tgamma(2.5)
takes 135 889 instructions where it took about 99 600 without them. Budgets (bytes as in the table): exp 5120, log 4608, pow 10 240,
sin 6912, tan 7168 (5632 and 5888 before the large-argument reduction, which they now hold), atan2
6144, erfc 8448, tgamma 14 336 (13 312 before its pairs, which it now holds), every function below
the exact tier's, and the tier's `.text` below 40 960 bytes (34 604 now) and three quarters of the
exact tier's (46 895).

### Range errors

`math_errhandling` is `MATH_ERRNO`: `fenv.h` supports no exception flag (§ The floating-point
environment), so errors are reported in errno alone, Annex F's
exceptions mapped as C99 §7.12.1 does. **EDOM** for an invalid operation: `sqrt` of a negative value
(not −0), `fmod`, `remainder` and `remquo` of an infinite x or a zero y, `fma` of an infinity times
zero or of infinities cancelling, `ilogb` of zero, an infinity or a NaN, and an integer rounding of a
NaN. **ERANGE** for overflow to an infinity (`ldexp`, `scalbn`, `fma`, `fdim`, `nextafter`, strtod and
the integer roundings out of range), for a pole (`logb` of zero), and for underflow: a result that is
subnormal or zero and not exact (`ldexp(3.0, -1075)` but not `ldexp(1.0, -1074)`; `nextafter` to or
toward a subnormal or zero). For the transcendental functions, whose values are inexact but at the
points C99 names, a tiny result counts as exact only for exp2 of an integer, pow of a power of two
to a power making the result's exponent an integer, and hypot when the remainder of its square root
is 0; any other tiny result sets ERANGE — the rare exact ones too (`pow(9 · 2^-716, 1.5)` is
27 · 2^-1074), C99 §7.12.1 leaving underflow's errno to the implementation. A NaN operand is no error,
and errno is otherwise left alone. The host's
library sets no errno (its `math_errhandling` is `MATH_ERREXCEPT`), so the tests hold errno to this
text.

## Non-local jumps

`setjmp.h`'s `jmp_buf` is `int[3]`, six bytes: SP on entry to `setjmp`, which points at its return
address; Y, the one register a function preserves besides SP (`abi.md` § Registers); and the return
address itself, kept because the caller's later calls may write over the stack word that held it.
`setjmp` and `longjmp` are the port's assembly members, `libc/arch/bitty8/src/setjmp.s` and
`longjmp.s`, since no C can read or set SP (§ Porting). `setjmp` is a function, not a macro, so it may also be called through
a pointer. It stores the three words and answers 0. `longjmp(env, val)` sets SP from `env`, writes
the return address back into the word SP points at, restores Y and returns there with `val` in D —
1 when `val` is 0 (C99 §7.13.2.1) — so the `setjmp` call returns a second time, from any depth, to a
frame that is still active.

With a 32-bit `int` the two are `libc/arch/bitty8/src/int32/`'s: a `jmp_buf` is then twelve bytes, `setjmp`
answers its 0 in X:D, and `longjmp` reads all four bytes of `val`, answering 1 only when all of them
are 0 (`0x10000` answers itself), its high word kept in the buffer's fourth word while X moves SP.

A, B, X and the flags are what any call leaves undefined, and nothing else need be restored: the
compiler keeps no variable in a register across a call, so every automatic object is in memory
and holds the value it had when `longjmp` was called. C99 promises that only for a `volatile` one,
and a program should rely on no more; the tests hold the `volatile` case. The peephole pass treats
the call as any other (`cc.md` § The peephole pass). The tests hold every context C99 §7.13.1.1
allows the call in, `x = setjmp(env)` as well, values from −32768 to 32767, jumps from two hundred
calls down and a hundred in a row leaving SP where it was, several buffers at once, and Y given back
(an assembly `main`).

## Diagnostics

`assert.h` has no include guard: each inclusion undefines `assert` and defines it again by whether
`NDEBUG` is defined at that point (C99 §7.2p1). With `NDEBUG` it is `((void)0)` and its argument is
never evaluated. Without, `assert(e)` is `((e) ? (void)0 : __yalibc_assert(#e, __FILE__, __LINE__,
__func__))`, one test and one call where it is written: 26 bytes for `assert(x)`, of which the four
pushed arguments, the call and the test make most, plus whatever evaluating `e` takes. The
expression's text is the preprocessor's `#e`, with white space between tokens made one space and
macros in it unexpanded.

`__yalibc_assert(expr, file, line, func)`, its own member of 230 bytes, writes on `stderr`

```
t.c:5: main: assertion failed: x == 1
```

— file, line (read as an `unsigned int`), function and expression, and a newline — then calls
`abort`, which flushes nothing, so whatever waits in stdout's buffer is lost; `stderr` is
unbuffered, so the line itself is written. The program ends as an abort does, `b8emu` exiting 134,
which is the status a host shell reports for the host's own failed assertion (128 + SIGABRT). The
tests hold the status and the exact line, which is worded unlike a host's, to this section.

## Signals

`signal.h` (C99 §7.14) has the six signals C99 names, numbered as Linux numbers them — `SIGINT` 2,
`SIGILL` 4, `SIGABRT` 6, `SIGFPE` 8, `SIGSEGV` 11, `SIGTERM` 15 — and `SIG_DFL`, `SIG_ERR` and
`SIG_IGN`, the pointers 0, −1 and 1, which no function has. `sig_atomic_t` is `signed char`, the one
width the CPU reads and writes in a single access, so −128 to 127, as `stdint.h`'s `SIG_ATOMIC_MIN`
and `SIG_ATOMIC_MAX` say. **No signal arrives but by `raise`**: the CPU's TRAP and IRQ are the
runtime's (§ Startup), and nothing in the library or the emulator generates one, which §7.14p4
allows.

The handlings are one table of sixteen pointers, indexed by the number and zero (`SIG_DFL`) until
set, defined by `raise`'s member; `signal` and `raise` share it through `src/signal/__signal.h`.

- **`signal(sig, func)`** makes `func` — a function, `SIG_DFL` or `SIG_IGN` — the handling of `sig`
  and answers the one it replaces, `SIG_DFL` for a signal never set. A number that is no signal (0, 1,
  3, 16, a negative one, …) or `func` `SIG_ERR` answers `SIG_ERR`, sets `errno` to `EINVAL` and changes
  nothing (§7.14.1.1p8).
- **`raise(sig)`** of a number that is no signal answers −1. At `SIG_IGN` it answers 0 and does
  nothing. At a function it first sets the handling back to `SIG_DFL` and then calls the function with
  `sig` — §7.14.1.1p3 lets the implementation reset or block, and yalibc resets, for `SIGILL` too — and
  answers 0 when it returns; a handler that should stay calls `signal` again.
- **The default action** ends the program abnormally, calling no `atexit` function and flushing
  nothing: `SIGABRT` through the `_abort` stub, as `abort` always has (`b8emu` exits 134), and any
  other through `_exit` with 128 plus its number — 130 for `SIGINT`, 143 for `SIGTERM` — which is how
  a host shell reports a death by that signal.

**`abort`** is `raise(SIGABRT)` followed by `_abort()` (§7.20.4.1): the program ends abnormally unless
a SIGABRT handler does not return (`longjmp`, or `exit`, which then calls the registered functions and
flushes as it always does). A handler that returns, or `SIG_IGN`, still ends in `_abort`. The cost is
`raise` and the table in every program that links `abort` — `assert` among them — where `abort` was
the one call of `_abort` (§ Size budget). PDCLib's `abort`, which this follows, calls `exit` after
`raise`, which would flush and call the registered functions; yalibc does not.

## Locales

`locale.h` (C99 §7.11) knows the "C" locale alone. Its `LC_` macros are `LC_ALL` 0, `LC_COLLATE` 1,
`LC_CTYPE` 2, `LC_MONETARY` 3, `LC_NUMERIC` 4, `LC_TIME` 5 and POSIX's `LC_MESSAGES` 6. **`setlocale(category, locale)`**
answers `"C"` for a `locale` of `"C"`, of `"POSIX"` (POSIX.1-2024's name for the same locale), of `""` (the native environment, which here is "C") or of
`NULL` (a query), and `NULL` for any other name (`"fr"`, `"posix"`, `"C.UTF-8"`) or a category that is
no `LC_` macro; nothing changes either way, there being nothing to change. The library's `ctype.h`,
`printf`, `strtod`, `strcoll` and `strxfrm` are the "C" locale's whatever is asked, as are the
multibyte encoding, UTF-8, and `wctype.h` (§ Multibyte and wide characters).

**`localeconv()`** answers one static `struct lconv` with the "C" values of §7.11.2.1:
`decimal_point` `"."`, the nine other strings `""`, and the fourteen `char` members `CHAR_MAX`. The
members are in the order PDCLib's `locale.h` gives them (C99 allows any), the `char` ones last and
together, so `sizeof (struct lconv)` is 34. `CHAR_MAX` is the unit's: 255 where its plain `char` is
unsigned and 127 where it is signed, and a unit may be compiled either way over one library
(§ Configuration). So `localeconv()` is also a macro (§7.1.4) passing the unit's `CHAR_MAX` to
`__yalibc_localeconv`, which writes it into the fourteen members on each call; the function itself, as
`(localeconv)()` or through a pointer, gives the library's, which a unit of the other `char` reads as
−1 or 127 against its own 127 or 255.

## Locale objects

POSIX.1-2024's locale objects, over the one locale: "C" is the POSIX locale, so there is one locale
object, `__yalibc_c_locale`, which holds nothing. **`locale_t`** is a pointer to its opaque structure,
defined under one guard in each header POSIX has define it — `ctype.h`, `langinfo.h`, `locale.h`,
`string.h`, `strings.h`, `time.h`, `wchar.h` and `wctype.h` — and **`LC_GLOBAL_LOCALE`** is
`(locale_t)-1`. A category's mask is its number's bit: `LC_COLLATE_MASK` 2, `LC_CTYPE_MASK` 4,
`LC_MONETARY_MASK` 8, `LC_NUMERIC_MASK` 16, `LC_TIME_MASK` 32, `LC_MESSAGES_MASK` 64, `LC_ALL_MASK` 126.

- **`newlocale(mask, locale, base)`** answers the object for `"C"`, `"POSIX"` or `""`, whatever the
  mask chooses and with or without a base (a base that is a locale object is that locale already). A
  mask with a bit outside `LC_ALL_MASK`, or a null name, is `(locale_t)0` and `EINVAL`; any other name,
  where the mask chooses a category, is `(locale_t)0` and `ENOENT` (its locale data is not available) —
  with a mask of 0 no category takes the name, so it is not looked at.
- **`duplocale`** answers the object again, for an object or for `LC_GLOBAL_LOCALE` (the global locale
  is "C" too); no memory is needed, so it cannot fail. **`freelocale`** does nothing, and the object
  stays usable.
- **`uselocale(newloc)`** keeps the program's current locale — `LC_GLOBAL_LOCALE` at first, or the
  object — and answers the one it was; a null `newloc` only asks; a `newloc` that is neither is
  `(locale_t)0` and `EINVAL`, nothing changed. No other function reads the choice, both being "C".
- **`getlocalename_l(category, locobj)`** answers `"C"` for each `LC_` category, `LC_ALL` among them,
  of the object or of the global locale, and a null pointer for a number that is no category.
- **`nl_langinfo(item)`** and **`nl_langinfo_l(item, locale)`** (`langinfo.h`; `nl_item` is `int`)
  answer the POSIX locale's string (XBD 7.3): `CODESET` `"UTF-8"` (§ Multibyte and wide characters),
  `D_T_FMT` `"%a %b %e %H:%M:%S %Y"`, `D_FMT` `"%m/%d/%y"`, `T_FMT` `"%H:%M:%S"`, `T_FMT_AMPM`
  `"%I:%M:%S %p"` — what strftime's `%c`, `%x`, `%X` and `%r` stand for — `AM_STR` `"AM"`, `PM_STR`
  `"PM"`, `DAY_1` … `DAY_7` `"Sunday"` … and `MON_1` … `MON_12` `"January"` … (the strings of
  `__yalibc_time_names`, § Time), `ABDAY_` and `ABMON_` their first three letters, `ALTMON_` and
  `ABALTMON_` the same as `MON_` and `ABMON_`, `RADIXCHAR` `"."`, `YESEXPR` `"^[yY]"`, `NOEXPR`
  `"^[nN]"`, and `""` for `ERA`, `ERA_D_FMT`, `ERA_D_T_FMT`, `ERA_T_FMT`, `ALT_DIGITS`, `THOUSEP` and
  `CRNCYSTR` (the locale has no currency symbol, where the page allows the empty string) and for a
  number that is no item. The items are numbered 0 to 78 in the order the function reads them. An
  abbreviation is written into one static array of four bytes, which the next call for an
  abbreviation overwrites, as the page allows; every other answer is a string constant.
- The functions that take a locale object are the functions without it, the object not read:
  `ctype.h`'s fourteen (`isalnum_l` … `toupper_l`), `wctype.h`'s eighteen (`iswalnum_l` … `wctrans_l`;
  `wctype_l`'s and `wctrans_l`'s numbers are `wctype`'s and `wctrans`'s), `strcoll_l`, `strxfrm_l`,
  `strerror_l` (strerror's message, a string no call overwrites), `strcasecmp_l`, `strncasecmp_l`,
  `wcscoll_l`, `wcsxfrm_l` and `strftime_l`. **`wcscasecmp_l`** and **`wcsncasecmp_l`** compare what
  `towlower` maps each character to, as unsigned values, so the ASCII letters alone lose their case.

Each of the 50 is its own member, and no member that existed calls one, so a program that names
none links what it did. `setlocale` is the one member that changed, for `LC_MESSAGES` and `"POSIX"`.

## Multibyte and wide characters

`stdlib.h`'s multibyte functions (C99 §7.20.7-8), `wchar.h` (§7.24) and `wctype.h` (§7.25) are
yalibc's own, written from C99's text alone, one function to a member (`libc/src/wchar/`,
`libc/src/wctype/`, and `stdlib/`, `inttypes/` and `stdio/` for theirs).

**The encoding.** The "C" locale's multibyte characters are UTF-8, and a wide character is one
`wchar_t` (`abi.md` § Data types: 16 bits, unsigned) holding a character of the Basic Multilingual
Plane, U+0000 to U+FFFF but the surrogates D800-DFFF, as its value. A multibyte character is
therefore one to three bytes, and **`MB_CUR_MAX` and `MB_LEN_MAX` are 3**: 00-7F alone; C2-DF and
one continuation byte 80-BF; E0-EF and two, the first A0-BF after E0 and 80-9F after ED. Everything
else is **EILSEQ**: an overlong spelling (C0 80, C1 BF, E0 80 80, E0 9F BF), an encoded surrogate
(ED A0 80 … ED BF BF), a continuation byte with no lead, a lead whose next byte does not continue it,
F5-FF, and **F0-F4, a character past U+FFFF**, which no `wchar_t` holds. `wcrtomb` refuses a
surrogate `wchar_t` the same way. U+FFFF converts like any character and as a `wint_t` equals
`WEOF` (0xFFFF, a noncharacter; `abi.md` § Data types).

A character past U+FFFF is refused rather than converted to and from a surrogate pair: C99 makes a
`wchar_t` hold every character of the locale (§3.7.3, §7.17p2), so a pair would be two wide
characters for one multibyte one — `mbrtowc` answering half a character and keeping the other in
`mbstate_t`, `wcrtomb` keeping a lone high surrogate across calls, and `MB_CUR_MAX` 4 — which no
conforming caller expects. Refusing them keeps each wide character one character and the conversions
stateless but for a character cut across calls. The cost is b8cc's `L"…"`, which writes a character
past U+FFFF as its surrogate pair (`cc.md` § Wide character constants and wide string literals): such
a literal holds two `wchar_t` that `wcstombs` refuses with EILSEQ. Every other wide literal converts
to the narrow literal of the same text and back.

**The state.** UTF-8 has no shift states, so `mblen`, `mbtowc` and `wctomb` with a null pointer answer
0, and `mbsinit` is true of any state but one in the middle of a character. `mbstate_t` holds the bits
of a character `mbrtowc` has read part of and the continuation bytes it still needs; a zeroed one is
the initial state. `mbrtowc` and `mbrlen` answer (size_t)-2 when every byte given is a prefix of a
character, keeping it, and the call that completes it answers the bytes it took; a byte that cannot
continue it is EILSEQ, checked at the byte (E0 then 9F is refused at the 9F, across calls too), and
leaves the initial state. A null `mbstate_t *` is each function's own static state: `mbrtowc`'s,
`mbrlen`'s and `mbsrtowcs`'s are three. `wcrtomb` and `wcsrtombs` neither read nor change the state.
`mbtowc` and `mblen` are `mbrtowc` from the initial state on every call, so a cut character is -1.

**The strings.** `mbsrtowcs` and `wcsrtombs` stop at the null character, which they store and after
which `*src` is a null pointer; at `len`, `*src` past the last character converted — `wcsrtombs` never
storing part of a character, so a `len` that will not hold the next one stops before it; and at a bad
sequence or a surrogate, with (size_t)-1, EILSEQ and `*src` at it. With a null `dst` neither reads
`len` nor changes `*src`. `mbstowcs` and `wcstombs` are the two from the initial state.

**POSIX's additions.** POSIX.1-2024 adds twelve functions to `wchar.h`, one member each. `mbsnrtowcs`
and `wcsnrtombs` are the two above over at most `nmc` bytes or `nwc` wide characters: a count that
ends between two characters stops there with `*src` after the last one; `mbsnrtowcs` reads a
character the count cuts into the state, and the next call finishes it. `wcpcpy` answers where it
wrote the null wide character and `wcpncpy` the first null one it wrote or `s1 + n`; `wcsnlen` stops
at `maxlen`; `wcsdup` copies into memory from `malloc`, a null pointer with ENOMEM where there is
none; `wcslcpy` and `wcslcat` answer the length they tried to make, as `strlcpy` and `strlcat` do
(§ POSIX strings). `wcscasecmp` and `wcsncasecmp` compare as `towlower` maps, ASCII alone.
`wcwidth` is 0 for the null wide character, 1 for one `iswprint` accepts and -1 for any other, and
`wcswidth` adds up at most `n` of them, -1 where one is not printable. `open_wmemstream` and the
`_l` forms are not provided. They are tested in yalibc's `tests/posix_wchar/` (5 programs).

**Classification.** In the "C" locale `wctype.h` classifies and maps ASCII alone, as C99 permits
(§7.25.2.1, §7.25.3.1): a wide character below 0x80 is in the classes `ctype.h` puts it in and maps as
`tolower` and `toupper` map it; every other — é, U+00A0, WEOF — is in no class and maps to itself.
`wctype` answers 1 to 12 for `"alnum"`, `"alpha"`, `"blank"`, `"cntrl"`, `"digit"`, `"graph"`,
`"lower"`, `"print"`, `"punct"`, `"space"`, `"upper"` and `"xdigit"`, `wctrans` 1 and 2 for
`"tolower"` and `"toupper"`, and each 0 for any other name, which `iswctype` and `towctrans` read as
the class of nothing and the mapping that changes nothing. `wctype_t` and `wctrans_t` are `unsigned
char`. `btowc` answers a byte below 0x80 as itself and WEOF for EOF and every byte from 0x80 up, which
is never a character alone; `wctob` answers EOF for every wide character from 0x80 up.

**The wide strings.** The functions of §7.24.4 compare `wchar_t` values, which are unsigned, so 0xFFFF
is above every other; `wcscoll` is `wcscmp` and `wcsxfrm` copies, the "C" locale's order; `wcstok`
takes C99's third argument and keeps its place there, so two strings may be split at once.

**The numeric conversions.** `wcstol`, `wcstoul`, `wcstoll`, `wcstoull`, `wcstoimax`, `wcstoumax`,
`wcstod`, `wcstof` and `wcstold` read the subject sequences of their narrow fellows through the same
cores — `__yalibc_strto`, `__yalibc_strtoll` and `__yalibc_strtod`, each told whether its string is of
`wchar_t` — so they read, round and set ERANGE exactly as `strtol` and `strtod` do (§ strtod). A wide
character past the basic character set is in no class there either, whatever its low byte: U+0131 is
no digit 1 and U+0120 no space. `wcstold` is `wcstod` under a second name, and with a binary32
`double` `wcstod` and `wcstold` are `wcstof` (§ The 32-bit double). A program converting to an integer
links none of the floating code.

**Wide input and output.** `fgetwc`, `getwc`, `getwchar`, `fgetws`, `ungetwc`, `fputwc`, `putwc`,
`putwchar`, `fputws` and `fwide` (§7.24.3) read and write a wide-oriented stream's UTF-8, as § Streams
describes: each is a function, none a macro, and each is a wide operation. A wide stream's
`mbstate_t` is the `FILE`'s own.

**The wprintf and wscanf families** (§7.24.2) take every directive of the printf and scanf families,
§ Formatted output and § Formatted input, over a wide format: `fwprintf`, `wprintf`, `swprintf` and
their `v` forms write wide characters, each through `fputwc` for a stream, and `fwscanf`, `wscanf`,
`swscanf` and theirs read them, from a stream through `fgetwc`, the one read past an item pushed back
with `ungetwc`, or from a wide string, whose null wide character or U+FFFF (`WEOF`) is its end. Their
cores are the narrow ones compiled a second time over `wchar_t` (§ Porting: `__yalibc_wformat`,
`__yalibc_wscan`, `__yalibc_wscan_float`), so they parse, convert, round and fail exactly as the narrow
ones do. What converts between the widths:

- **Output.** `%c` writes its `int` as `btowc` makes it a wide character — a byte from 0x80 up, which
  is none, an encoding error — and `%s` its multibyte string as `mbrtowc` reads it, the precision the
  most wide characters written; `%lc` and `%ls` write their wide characters as they are, `%c` and `%lc`
  of 0 a null wide character. The width counts wide characters. An encoding error writes nothing of its
  conversion, sets EILSEQ and makes the answer negative; the rest of the output is written. `swprintf`
  stores at most n − 1 wide characters and a null one, and output of n or more — unlike `snprintf` —
  answers a negative value (§7.24.2.3p3); n of 0 stores nothing.
- **Input.** `%c`, `%s` and `%[` store the multibyte characters of the wide characters they read, as
  `wcrtomb` makes them, and with `l` the wide characters themselves; a scan list holds any wide
  character, its ranges comparing `wchar_t` values. A surrogate stored as multibyte is an encoding
  error, an input failure with EILSEQ.

The narrow families' `%lc`, `%ls` and `%l[` and the wide families' `c`, `s` and `[` share their
conversions, `__yalibc_format_wide` and `__yalibc_scan_wide`. A program of the wide functions links the
floating formatter or reader only when b8cc imports it, as a narrow one does: `wprintf(L"%d", n)`
links none of the floating code.

**`wcsftime`** (§7.24.5.1) is `strftime.c` compiled a second time over `wchar_t` (§ Porting): the
format's characters, any wide character among them, are copied as they are, and each conversion is
written as `strftime` writes it; output and its null wide character that do not fit `maxsize` answer
0. `wchar.h` declares `struct tm` as an incomplete type, which `time.h` completes.

## Time

`time.h` (C99 §7.23) is yalibc's own, written from C99 alone, its POSIX.1-2024 and C23 additions from
those texts alone. **`time_t` is a signed 64-bit `long
long`** of seconds since 1970-01-01 00:00:00 UTC, leap seconds not counted, so it has no year-2038
limit and reaches back before 1970; **`clock_t` is `unsigned long`** and **`CLOCKS_PER_SEC` 1000**.

- **`time`** answers the target's `_time` (`abi.md` § Stubs: the `time` service, which `b8emu
  --time SECONDS` fixes for a run that must answer the same every time), storing it through a
  non-null pointer; −1 where the target has no clock (the none host).
- **`clock`** answers the target's cycles since reset over the cycles in a tick: on Bitty8 the
  nominal 300,000 cycles a second, one per instruction (`bitty8.md` §5), make a tick of exactly 300
  cycles, so a tick is a millisecond and the count wraps after 2³² ms, about 49.7 days. A finer tick
  would wrap sooner (a microsecond one after 71.6 minutes) and could not be exact: a cycle is 3⅓ µs.
  It answers `(clock_t)-1` where the target counts no cycles. The program's time is the machine's
  whole run, there being one program.
- **`difftime`** takes `time1 − time0` unsigned, the smaller from the larger, so it never overflows,
  and converts it to `double` once: it is the one function of the header with a floating result, and
  the only one whose program links soft-float.
- **There are no time zones**: the one zone is UTC and there is no time-zone database. `localtime` is
  `gmtime`, answering the same static structure, and `mktime` reads its structure as UTC.
  **`gmtime`** breaks a time down in the proleptic Gregorian calendar, `tm_isdst` 0, and answers
  `NULL` when the year does not fit `tm_year`'s `int`: past year 34667 (or before −30868) beside a
  16-bit `int`, past 2147485547 beside a 32-bit one. **`mktime`** normalizes every field, each of
  which may be out of its range or negative (a 13th month is the next year's January, a 0th day the
  previous month's last, a 60th second the next minute's first), ignores `tm_wday`, `tm_yday` and
  `tm_isdst`, writes the normalized fields back with `tm_isdst` 0 and answers the time; it answers −1
  with the structure untouched only when the normalized year does not fit `tm_year`. With a 64-bit
  `time_t` no sum of `int` fields overflows. A time of −1 (1969-12-31 23:59:59) is also a time.
- **`asctime`** writes §7.23.3.1's `"%.3s %.3s%3d %.2d:%.2d:%.2d %d\n"`, `"Sun Sep 16 01:03:52
  1973\n"`, without printf, so a program calling it links none. Where C99 leaves the result undefined
  its static array still holds it: a field out of range is written in full (`25:-03:100`), a day or
  month with no name as `???`, the year of any width (`tm_year + 1900` taken in a `long`).
  **`ctime`** is `asctime(localtime(timer))`, `NULL` where `localtime` is.
- **`strftime`** writes every conversion of §7.23.3.5 as the "C" locale has them (p7): English names,
  `%c` `"%a %b %e %T %Y"`, `%x` `"%m/%d/%y"`, `%X` `"%T"`, `%r` `"%I:%M:%S %p"`, `%p` `AM`/`PM`; `%z`
  is `+0000` and `%Z` `UTC`. `%U` counts weeks from the year's first Sunday and `%W` from its first
  Monday, the days before in week 0; `%V` is the ISO 8601 week, Monday first and week 1 holding
  January 4th, with `%G` and `%g` the year that week is in (2005-01-01 is 2004's week 53, 2008-12-29
  2009's week 1). Every `E` and `O` modifier is read and ignored, as p7 says. `%Y` and `%G` write the
  year as it stands, any width; `%C` is the year over 100 truncated, two digits at least, and `%y`
  and `%g` the last two digits of the year's magnitude, so year −250 is `-250 -02 50`. A conversion
  C99 does not define is written as it stands (`%q`), a `%` ending the format as itself. It answers 0
  when the characters and the null character do not fit in `maxsize`, and writes nothing when
  `maxsize` is 0. `wcsftime` is the same text compiled over wide characters (§ Multibyte and wide
  characters).
- **`gmtime_r` and `localtime_r`** (POSIX.1-2024) break a time down into the caller's structure
  and answer it, through `gmtime`'s own `__yalibc_tm`, so a program calling `gmtime` links neither and
  one calling `gmtime_r` links not `gmtime`'s static structure; where the year does not fit `tm_year`
  they answer `NULL` with EOVERFLOW, the structure untouched. `localtime_r` is `gmtime_r`.
  **`timegm`** (C23 §7.29.2.4; POSIX.1-2024 does not have it) reads its structure as UTC and
  normalizes it as `mktime` does — it is a call of `mktime`, UTC being the one zone. `gmtime` itself
  still sets no `errno` where it answers `NULL`, which would cost every program calling it the store.
  POSIX.1-2024 removed `asctime_r` and `ctime_r` (Austin Group Defect 1410), so yalibc has neither.
  POSIX.1-2024's `tm_gmtoff` and `tm_zone` members of `struct tm` are not provided: `struct tm` is
  C99's nine `int`s, and setting two more would grow `gmtime`.
- **`strptime`** (POSIX.1-2024) reads a string by a format into the fields its conversions name and
  leaves the others as they were; it answers the first byte not read, or `NULL` when the string does
  not match. Every conversion POSIX.1-2024 lists is read, in the "C" locale: names English, whole or
  their first three letters, either case; `%c` `"%a %b %e %H:%M:%S %Y"`, `%x` and `%D` `"%m/%d/%y"`,
  `%X` and `%T` `"%H:%M:%S"`, `%r` `"%I:%M:%S %p"`, `%R` `"%H:%M"`, `%p` AM or PM, `%F` `%Y-%m-%d`
  with a year of any width. A white-space byte of the format, `%n` and `%t` skip any white space,
  none included; every conversion but `%%` and `%z` skips white space before what it reads, as `%e`'s
  space-padded day needs. A number has at most the digits of its range's largest value (`%d` 2, `%j`
  3, `%Y` 4, `%C` and `%y` 2), leading zeros counting among them, or as many as a width allows, which
  counts a sign too (`%F`'s width bounds its three numbers and two hyphens together); a value outside
  its range refuses the string. `%C` and `%y` together make `tm_year` in either order, `%C` alone the
  century's year 00, `%y` alone 1969 to 2068; a sign is accepted before `%C`, `%y` and `%Y`, as POSIX
  allows, `%C`'s making the year negative; `%Y`, `%F` or `%s` after them makes the year alone. `%I`
  sets `tm_hour` with `%p`'s half of the day, the morning without one, and `%p` alone sets nothing.
  `%j` sets `tm_yday`, `%u` `tm_wday` (7 is Sunday), and no field is computed from another. `%s` sets
  every field as `gmtime` does; `%Z` reads UTC or GMT and sets `tm_isdst` 0; `%g`, `%G`, `%U`, `%V`,
  `%W` and `%z` (±hhmm) are read and set nothing, their effect being unspecified. `E` and `O` are read
  and ignored where POSIX names them, the "C" locale having no alternative forms, and refuse the string
  elsewhere (`%EH`), as does a conversion POSIX does not name.

The calendar's arithmetic is `__yalibc_tm` (time to fields, which `gmtime`, `gmtime_r`, `mktime` and `strptime`'s `%s` share; days
counted from 0000-03-01 in 400-year eras of 146097 days, so a leap day ends its year), and the names
are `__yalibc_time_names` (the days, then the months), the abbreviations being their first three
letters.

## Pseudo-random numbers

`rand` is a linear congruential generator over 16 bits of state:

```
next = next * 25173 + 13849   (mod 65536)
rand() = next >> 1            (0 … RAND_MAX)
```

The constants satisfy Hull–Dobell (13849 is odd, 25173 − 1 is a multiple of 4), so the state runs
through all 65536 values before it repeats. `rand` answers the top 15 bits, the better ones of a
power-of-two modulus. The state is an `unsigned short`, so the sequence is the same with a 32-bit
`int`. `srand(seed)` sets `next` to `seed` (its low 16 bits), and before any `srand` the state is 1, as
if `srand(1)` had been called (C99 §7.20.2.2). The sequence is fixed: the tests compute it from the
formula and hold `rand` to it. The C
standard's example generator needs a 32-bit `long` of state, which the compiler does not yet have.

POSIX's **`rand_r(seed)`** steps the same generator over the caller's `unsigned`, so its sequence from
a seed is `srand`'s from that seed. The **`drand48` family** is POSIX.1-2024's exact 48-bit generator,
X' = (aX + c) mod 2⁴⁸ with a = 0x5DEECE66D and c = 0xB, kept as three `unsigned short`s and stepped in
`__yalibc_rand48` by 16-bit pieces, so it needs no 64-bit arithmetic. `drand48` and `erand48` answer
X / 2⁴⁸ exactly (with `-mdouble=32`, the top 24 bits), `lrand48` and `nrand48` the top 31 bits,
`mrand48` and `jrand48` the top 32 bits as a signed `long`; the `e`, `n` and `j` forms step the
caller's X. `srand48(v)` sets X to v's low 32 bits and 0x330E below them, `seed48` sets all 48 bits and
answers the previous ones in a static array, and `lcong48` sets X, a and c, which `srand48` and
`seed48` put back. Before any of them X is 0x1234ABCD330E, the traditional value. The tests compute the
sequences in 128-bit sysl arithmetic and hold the family to them.

POSIX's **`random`** answers numbers from 0 to 2³¹ − 1 from an additive feedback generator over a
state array of 32-bit words, yalibc's own code for the arrangement published for BSD's `random`
(`__yalibc_random`, the member the four functions share; from seed 1 the default array starts
1804289383, 846930886, as other systems' do, though the layout of a state array is yalibc's): a
table of d words stepped as x[n] = x[n − d] + x[n − s] modulo 2³², each number the new word without
its lowest bit. **`initstate(seed, state, size)`** chooses d by the array's size — 32 to 63 bytes
d = 7, 64 to 127 d = 15, 128 to 255 d = 31, 256 or more d = 63 (s is 3 for 7 and 31, 1 for 15 and 63:
primitive trinomials, so the lowest bits alone run 2^d − 1 steps) — and 8 to 31 bytes the congruential
generator x = 1103515245 x + 12345 modulo 2³², a number its low 31 bits; fewer than 8 answers NULL.
The array is read as 32-bit words, its first the degree and the position in the table, so
**`setstate`** resumes an array exactly where it was left, and answers NULL for an array whose first
word no state could hold; both answer the array used before. **`srandom(seed)`** fills the table of
the array in use — the seed, then 16807 times the word before modulo 2³¹ − 1 — and steps it 10 d
times. Before any call the array is the library's own of 128 bytes, seeded with 1, as POSIX says,
made on the first call, so a program that never calls the family holds none of it. The sequence is
not POSIX's to fix; the tests compute it in sysl from this description (`tests/gen/rand.sysl`).

## Memory allocation

`malloc`, `free`, `calloc` and `realloc` (C99 §7.20.3) are C over the `_sbrk` stub, four members
sharing the internal `__heap.h`. The heap is one run of blocks from where the break stood at the first
`malloc` up to the break, which the emulator's `_sbrk` keeps `sbrk_margin` (256 by default) bytes
below the stack and `--host none`'s keeps at or below `heap_top` (`abi.md` § Stubs, § The none host).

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

POSIX's **`posix_memalign(memptr, alignment, size)`**: every block is already even, `sizeof(void *)`,
so an alignment of 2 is `malloc`'s; a greater one `malloc`s alignment bytes more and, when the payload
is not where it must be, gives the bytes before the aligned address back as a free block of their own
— at least a header, the address and the payload being even — and the tail as `malloc` cuts one. It
answers 0 with `*memptr` set, EINVAL for an alignment that is not a power of two multiple
of `sizeof(void *)`, or ENOMEM, `*memptr` and `errno` left alone. **`reallocarray(p, nmemb, size)`** is
`realloc(p, nmemb × size)`, ENOMEM when the product passes `size_t`, p left alone. `qsort_r` is
`qsort` with a third argument passed to every comparison, last, as POSIX.1-2024 has it.

The allocator takes itself to be the break's only mover: a program that moves the break with `_sbrk`
itself must not also use `malloc`. The tests hold what is portable — contents kept across `realloc`,
results even and disjoint, `calloc` zeroing, a 2000-operation fixed-seed stress run's counts and
checksum — to what host clang's library gave, captured once, and where each block lands, how far the break moves, exhaustion and
`calloc`'s overflow to this section.

## POSIX strings

`string.h`'s POSIX functions (POSIX.1-2024): **`strnlen(s, maxlen)`** reads at most `maxlen` bytes;
**`stpcpy`** answers the end of what it copied, its NUL; **`stpncpy`** pads with NULs as `strncpy` does
and answers the first of them, or `dst + n` when there is none; **`memccpy(dst, src, c, n)`** stops after
the first `(unsigned char)c`, answering the byte after it, or NULL when none was among the n;
**`memmem`** finds a byte string in another, an empty needle at the haystack's start (its definition
in POSIX.1-2024); **`strdup`** and **`strndup`** copy into memory from `malloc`, NULL with ENOMEM when
there is none, `strndup` at most n bytes and always a NUL; **`strtok_r`** is `strtok` with its place in
the caller's pointer, so two scans interleave; **`strlcpy(dst, src, size)`** copies what fits of `src`
with a NUL — none when size is 0 — and **`strlcat`** appends what fits after `dst`'s string within
size, each answering the length it tried to make, `strlen(src)` and the bytes of `dst`'s string within
size plus `strlen(src)`, so a result of size or more says the copy was cut; **`strerror_r(errnum, buf,
buflen)`** is the XSI form: it writes `strerror`'s message (§ Errors), answering 0, EINVAL for a number
`strerror` does not know (writing "Unknown error" all the same), or ERANGE when the message and its
NUL do not fit, writing what fits with a NUL.

`strings.h` (a new header, a template like `string.h` for `size_t`): **`ffs`**, **`ffsl`** and
**`ffsll`** answer the position of the lowest set bit from 1, or 0 for 0; **`strcasecmp`** and
**`strncasecmp`** compare as `strcmp` and `strncmp` do after `tolower` of each byte as an `unsigned
char`, the "C" locale's.

## The environment

A Bitty8 program starts with an empty environment; it holds what **`setenv`** and **`putenv`** put
in it, and **`getenv`** reads that. The environment is the array **`environ`** points at (`unistd.h`
declares it; a member of its own): "name=value" strings ended by a null pointer, at first an empty
array of the library's. A program may read it, and may point it at an array of its own, or at
nothing, which is an empty one too. A program calling `getenv` alone links `getenv`, `environ`,
`strncmp` and `strcspn`, and no allocator. `environ` is a name the C standard leaves to the program:
one that defines an `environ` of its own and calls `getenv` gets its own object read as the
environment.

**`setenv(name, value, overwrite)`** copies both strings into one from `malloc`; a variable already
there keeps its value when overwrite is 0 and otherwise gets the new string; a new one is added at the
end. A null or empty name or one holding '=' is EINVAL, and no memory ENOMEM, the environment left as
it was. **`putenv(string)`** makes the caller's string itself the entry, in place of the variable of
its name or at the end, so writing to the string changes the environment; a string with no '=' is a
name, whose variable is removed (an empty one is EINVAL, as `unsetenv`'s). **`unsetenv(name)`** takes
every entry of the name out and moves the entries after it up; a missing name is no error.
**`secure_getenv`** is `getenv`, no process having ids that differ.

Two things are shared by `setenv` and `putenv` (`__yalibc_env_put`) and by them and `unsetenv`
(`__yalibc_env_drop`). The array: one the library made last is grown with `realloc`; any other — the
first empty one, or one the program pointed `environ` at — is copied into a new one and left alone.
The strings: only those `setenv` made are freed when they are replaced or removed (a pointer `getenv`
answered for one is then no longer good, which POSIX allows), so they are kept in a list, one pointer
each; `putenv`'s and the program's own are never freed. `setenv` takes its place in the list before
it changes anything, so a failure leaves the environment whole.

## Memory streams

**`fmemopen(buf, size, mode)`** opens a stream over size bytes of memory, and
**`open_memstream(bufp, sizep)`** one that writes into memory it takes from `malloc` and grows
(POSIX.1-2024). A memory stream is a slot of the stream table like any other, so `FOPEN_MAX` counts it
and a full table is EMFILE; its fd is −1 − its slot. The stream core reaches every file through four
pointers (§ Porting), set to the stubs statically; the first memory stream puts `__yalibc_mem_open`'s
four in their place, which serve a negative fd from the slot's memory (`__yalibc_mems`, `FOPEN_MAX`
entries of `.bss`) as the stubs serve a file and hand any other fd to the stub. So
`ftell`, `fseek`, `ungetc`, the update rules, `setvbuf` and the formatted functions are the core's own,
and a program that never opens a memory stream links none of it: the pointers cost the core 2 bytes of
`.data` each and a byte of `.text` per call. A flag the core tested instead would have cost every
program calling `putchar` 31 bytes (6.4%). A memory stream starts unbuffered, so the memory follows
every write; `setvbuf` may give it a buffer, which the memory then follows at each flush.

`fmemopen`'s modes: r reads, w writes, a appends, a `+` anywhere after the first letter does both, and
a `b` changes nothing; any other first letter is EINVAL. Reads stop at the end of the contents, which
is size for r and r+, 0 for w and w+ (whose first byte is made a NUL), and for a and a+ the first NUL
within size, or size when there is none, where the position starts too; an append writes at the end of
the contents wherever the stream was moved. A write that moves the end of the contents writes a NUL
after them where it fits, and one within them none; the memory never grows, so a write past it is
short and its error ENOSPC. `fseek` moves anywhere from 0 to size, SEEK_END from the end of the
contents; past them is EINVAL. A size of 0 is taken: every read is at the end, every write fails.
With buf null the size bytes come from `malloc`, freed at `fclose`, for a mode with `+` alone (EINVAL
otherwise), ENOMEM when the heap has no room.

`open_memstream` writes only (a read is EBADF), at the position, which starts at 0. A write past the
end of the contents — after a move there — fills the gap with NULs; the memory grows by half again
when it must grow at all, and the contents are always followed by a NUL that is not counted. The
buffer and its size are published at `*bufp` and `*sizep` from the open — an empty string — and after
every write, move and close, the size the smaller of the position and the length of the contents, so
they are as POSIX has them after each `fflush` and at `fclose`; after `fclose` the buffer is the
caller's to free. A write the heap has no room for fails with ENOMEM and sets the error indicator, the
buffer and size as they were. A null bufp or sizep is EINVAL.

## POSIX input and output

**`getdelim(lineptr, n, delimiter, stream)`** reads up to and including the first `(unsigned
char)delimiter` or to the end of the file, and **`getline`** is `getdelim` with '\n'; a NUL among the
bytes is an ordinary byte. The buffer is taken from `malloc` when `*lineptr` is null, whatever `*n`
says (16 bytes), and grown with `realloc` by half again and 16 whenever the bytes and the NUL would
not fit (16, 40, 76, …), never past `SSIZE_MAX` and the NUL; a caller's buffer the line and its NUL
exactly fill is kept. They answer the bytes stored, or −1: at the end of the file before any byte,
with the end-of-file indicator set and the buffer as it was; or with the error indicator set and
EINVAL for a null lineptr or n, ENOMEM when the buffer cannot grow, EOVERFLOW for a line of more than
`SSIZE_MAX` (32767) bytes. `ssize_t` is `size_t`'s signed type, `ptrdiff_t`, 16 bits at either width
of `int`.

**`asprintf`** and **`vasprintf`** format as `sprintf` does into memory from `malloc` of exactly the
length and a NUL, answering the length: `vsnprintf` measures, then writes. With the heap taken they
answer −1, ENOMEM, and set the pointer to NULL, as POSIX.1-2024 has it.

## Byte order

`endian.h`'s `htobe16`, `htole16`, `be16toh`, `le16toh` and their 32- and 64-bit forms are macros —
POSIX allows them to be — over three members, `__yalibc_bswap16`, `__yalibc_bswap32` and
`__yalibc_bswap64`, called only by the big-endian forms; Bitty8 is little-endian, so the `le` forms are
the value cast to the width. Each macro reads its argument once. `BYTE_ORDER` is `LITTLE_ENDIAN`
(1234); `BIG_ENDIAN` is 4321.

## Internet addresses

POSIX puts AF_INET in `sys/socket.h` and the address types in `netinet/in.h`, which `arpa/inet.h`
includes. yalibc gives the part of each that needs no system: **`sys/socket.h`** has `sa_family_t`
(`unsigned short`), `socklen_t` (`uint32_t`, at least 32 bits as POSIX asks), `struct sockaddr`,
`struct sockaddr_storage` and AF_UNSPEC 0, AF_UNIX 1, AF_INET 2 and AF_INET6 10, Linux's numbers;
**`netinet/in.h`** the types, structures and macros of the table above, `in6addr_any` and
`in6addr_loopback` as members of their own, the `IN6_IS_ADDR_` tests as calls of one member,
`__yalibc_in6_is`, so each reads its argument once, and the byte-order functions; **`arpa/inet.h`**
`inet_pton` and `inet_ntop`. `htonl`, `htons`, `ntohl` and `ntohs` are functions, each a member.

**`inet_pton(af, src, dst)`** answers 1 having stored the address in network byte order, 0 for a text
that is not one (dst left alone), or −1 with EAFNOSUPPORT for a family other than AF_INET and
AF_INET6. AF_INET's text is exactly four decimal parts of one to three digits, each at most 255;
leading zeros are allowed, as POSIX.1-2024 says, and read as decimal, so 010 is 10. AF_INET6's is eight
groups of one to four hexadecimal digits, either case, with one "::" for one or more zero groups, the
last 32 bits optionally an AF_INET address (RFC 4291 §2.2).

**`inet_ntop(af, src, dst, size)`** writes AF_INET as d.d.d.d and AF_INET6 as RFC 5952 recommends:
lowercase, no leading zeros, the longest run of two or more zero groups — the first of two as long —
as "::", a single zero group as 0, and an IPv4-mapped address (::ffff:0:0/96) in its mixed form. It
answers dst, or NULL with ENOSPC when the text and its NUL do not fit in size (nothing written), and
EAFNOSUPPORT for another family. `INET_ADDRSTRLEN` (16) and `INET6_ADDRSTRLEN` (46) always fit.

The obsolescent pair is there too. **`inet_addr(cp)`** takes the older notation, one to four numbers
separated by '.', each as C writes an integer — hexadecimal after 0x or 0X, octal after another
leading 0 (so 010 is 8 here), decimal otherwise: every number but the last is one byte and the last
fills the bytes that remain (a.b.c.d, a.b.c with a 16-bit c, a.b with a 24-bit b, a alone all 32
bits). It answers the address in network byte order, or `(in_addr_t)(-1)` when the whole of cp is not
one — a number too great for its bytes, an empty or a fifth number, a digit its base has not, a sign,
white space — which 255.255.255.255 answers as well. **`inet_ntoa(in)`** writes d.d.d.d in a buffer
of its own, 16 bytes, written again by each call.

## POSIX utilities

**`a64l(s)`** reads a number in radix 64, the least significant digit first — '.' is 0, '/' 1, the
digits 2 to 11, the capitals 12 to 37 and the small letters 38 to 63 — up to six digits or the first
character that is none, and answers its 32 bits as a signed `long`; an empty string is 0.
**`l64a(value)`** writes the low 32 bits of value that way in a buffer of its own, no digit after the
last that is not zero, so 0 is the empty string; a negative value is written as its 32 bits, which
`a64l` gives back.

**`getsubopt(&options, keys, &value)`** takes the first suboption off a comma-separated list: its
comma becomes a null byte and `options` moves past it (or to the list's end); `value` is left after
the suboption's first '=', or null where it has none; and the answer is the index of the first of
`keys` equal to the name before the '=', or −1 for a name that is none of them — `value` set all the
same, and the '=' left in place, so the suboption's start still reads as the whole of it.

## Stream locks

POSIX's **`flockfile`**, **`ftrylockfile`** and **`funlockfile`** lock a stream for one thread
against the others. There is one thread (§ Threads), which is never kept waiting and of which nothing
can tell whether it holds a lock, so `flockfile` and `funlockfile` do nothing and `ftrylockfile`
answers 0; no count is kept, and `FILE` is as it was. **`getc_unlocked`**, **`getchar_unlocked`**,
**`putc_unlocked`** and **`putchar_unlocked`** are `getc`, `getchar`, `putc` and `putchar`, each a
member that calls it.

## Path names

`libgen.h` is yalibc's own, written from POSIX.1-2024 alone. Both functions take the path as text and
look at no file; each writes into its argument, as POSIX allows, and answers a pointer into it or to
a constant string.

- **`basename(path)`** answers the last component with its trailing '/'s overwritten by a NUL:
  `usr/` is `usr`, `a//b//` is `b`. A path of '/'s alone is `/` — `//` too, yalibc's choice where
  POSIX leaves it to the implementation — and a null pointer or an empty string `.`.
- **`dirname(path)`** cuts the path by a NUL after the directory holding the last component, the
  trailing '/'s not counting as part of it and the '/'s before it dropped: `a//b//` is `a`, `/usr/lib`
  `/usr`, `/a/../b` `/a/..` (a `..` before the last component stays). The root's children answer `/`,
  as do '/'s alone, `//` among them; a path with no '/', a null pointer and an empty string answer `.`.

## Search tables

`search.h` is yalibc's own, written from POSIX.1-2024 alone; each function is a member.

- **`hcreate(nel)`** makes the one table, room for exactly `nel` entries (one when `nel` is 0), from
  `calloc`; it answers 0 with ENOMEM when there is no memory, and 0 when a table already exists, which
  it keeps. **`hsearch(item, action)`** finds the entry whose key `strcmp` makes equal; ENTER puts a new
  one in the first empty entry from the key's hash on (h × 31 + each byte, modulo the size, the next
  entry on a collision) and answers it, and answers an entry found as it stands. FIND of a key not
  there answers NULL and leaves `errno`; ENTER into a full table, or with no table, answers NULL with
  ENOMEM. **`hdestroy`** frees the table, not the keys and data it points to; `hcreate` may follow.
- **`lfind(key, base, nelp, width, compar)`** answers the first element `compar(key, element)`
  answers 0 for, or NULL; **`lsearch`** appends the key's `width` bytes when it finds nothing, counts
  it in `*nelp`, and answers the copy. The table must have room.
- **`tsearch`, `tfind`, `tdelete` and `twalk`** keep an **unbalanced binary search tree**: a node is
  the element's pointer and two children, 6 bytes from `malloc` at either width of `int`, and its
  first member is the element's pointer, so a `posix_tnode *` (POSIX.1-2024's `typedef void
  posix_tnode`) reads as a pointer to the element's. The tree's shape is the order of insertion, so a
  sorted insertion makes a list: a balanced tree would bound the depth, at the cost of a balance field
  per node and rotations in `tsearch` and `tdelete` on an 8-bit target where the four members are 515
  bytes together. `tsearch` answers the node found or the new leaf, NULL when `rootp` is null or
  there is no memory (the tree untouched); `tfind` finds without adding. `tdelete` answers the deleted
  node's parent, `rootp` itself for the root, NULL for a key not there; a node with one child gives way
  to it, one with two to its successor, the leftmost node of its right subtree, moved into its place, so
  every other node keeps its element. `twalk` visits depth first, left to right: a node with children
  as `preorder` before its left subtree, `postorder` between and `endorder` after its right one (a node
  with one child too), a leaf once as `leaf`, each with its depth, the root's 0; it is recursive, a
  frame per level.
- **`insque(element, pred)`** links an element just after `pred` in a queue whose elements begin
  with their forward and backward pointers, linear or circular; a null `pred` starts a linear queue,
  both pointers null. **`remque`** joins the element's neighbours and leaves its own pointers.

## Pattern matching

`fnmatch.h` is yalibc's own, written from POSIX.1-2024 and its shell's pattern rules (XCU 2.14) alone.
**`fnmatch(pattern, string, flags)`** answers 0 for a match and `FNM_NOMATCH` (1) for none; the flags
have Linux's values, `FNM_PATHNAME` 1, `FNM_NOESCAPE` 2, `FNM_PERIOD` 4 and `FNM_CASEFOLD` 16, with
`FNM_IGNORECASE`, which POSIX.1-2024 added beside it, the same. `?` is any one character, `*` any run,
taken shortest first and one character longer at each failure, so a pattern is matched without
recursion. A bracket expression is a set of characters, ranges by byte value (the "C" locale's
collation), `!` first negating it, `]` first and `-` first or last standing for themselves, the
twelve classes of `ctype.h` by name (`[:alpha:]` …; a name no class has holds nothing), and `[.c.]`
and `[=c=]` the one character `c` — the "C" locale has no collating element of more than one
character, and one written so matches nothing. Without `FNM_NOESCAPE`, `\` makes the next character
ordinary, within brackets too, and a trailing `\` is itself; with it, `\` is ordinary. A `[` that no
`]` closes is itself. `FNM_PATHNAME` keeps `*`, `?` and brackets from taking a '/'; `FNM_PERIOD`
keeps them from a leading '.', which is the first character, or with `FNM_PATHNAME` one after a '/';
`FNM_CASEFOLD` matches letters of either case, in ranges and classes too.

## Command options

POSIX puts `getopt` in `unistd.h`, beside the descriptor functions (§ Descriptors). Each of the five
is its own member (the
variables `optind` and `opterr` in `.data`, `optarg` and `optopt` in `.bss`), so a program defining
its own `getopt` or `optind` keeps it.
**`getopt(argc, argv, optstring)`** follows POSIX.1-2024 and XBD 12.2's guidelines: it answers the next
option character, reading a group (`-ab`) one character a call; it answers −1 without moving `optind`
at a null element, one not starting with `-`, or `-` alone, and −1 after `--`, `optind` past it. An
option followed by `:` in `optstring` takes the rest of its element (`-oval`) or the whole next one
(`-o val`, `optind` moving 2), even one starting with `-`; when that would pass `argc` the argument is
missing, `optind` then `argc` + 1. An unknown option, or `:`, answers `?`; a missing argument `:` when
`optstring` begins with `:` (after an optional `+`, which changes nothing) and `?` otherwise; `optopt`
is the option either way. Unless `optstring` begins with `:` or `opterr` is 0, an error writes
`<argv[0]>: illegal option -- c` or `<argv[0]>: option requires an argument -- c` and a newline on
`stderr`, so `getopt` links the stream core. Where `getopt` is within a group is kept apart from
`optind` and starts over whenever `optind` is not the element it was in, so a program rescans by
setting `optind` to 1.

## Descriptors

POSIX.1-2024's functions over file descriptors are thin C over the stubs (`abi.md` § Stubs), each its
own member, so a program defining its own `read` or `open` keeps it; the stream functions call the
stubs, not these, so they work beneath such a program. **`unistd.h`** has `read`, `write`, `close`,
`lseek`, `isatty` and `unlink`, `STDIN_FILENO`, `STDOUT_FILENO` and `STDERR_FILENO`, `SEEK_SET`,
`SEEK_CUR` and `SEEK_END` (stdio.h's values), `ssize_t` (`size_t`'s signed type, as `stdio.h` has
it), `off_t` and `_exit`. `off_t` is `long`, the offset `_lseek` takes and `fseek` and `ftell` use;
`sys/types.h`, `unistd.h`, `fcntl.h` and `sys/stat.h` each define it, behind the same guard.
**`fcntl.h`** is the port's header, as `errno.h` is (§ Porting), since its values are the stubs': `open`
(its `mode`, a `mode_t` — `unsigned int` — read only with `O_CREAT`), `creat` (`_open` with
`O_WRONLY | O_CREAT | O_TRUNC`), `mode_t`, `off_t`, the `SEEK_` values, the nine permission bits with
their three masks (`S_IRWXU` 0700 … `S_IXOTH` 01, POSIX's values), and the flags. Those `_open` has a
bit for — `O_RDONLY`, `O_WRONLY`, `O_RDWR`, `O_ACCMODE` (3), `O_CREAT`, `O_TRUNC`, `O_APPEND`,
`O_EXCL` — are each spelled as `sys/b8stubs.h` spells it, so the two headers are included together (an
identical redefinition is allowed, C99 §6.10.3p2). The rest of POSIX's take bits above them and `open`
serves them itself, the service never seeing them: `O_CLOEXEC`, `O_CLOFORK`, `O_NOCTTY`, `O_NONBLOCK`,
`O_SYNC`, `O_DSYNC`, `O_RSYNC` and `O_TTY_INIT` (0) ask for what is already so — there is no exec, no
fork and no controlling terminal, and the service's reads and writes neither wait on another process
nor hold bytes back — and `O_NOFOLLOW` is accepted, the stubs having no way to tell a symbolic link.
`O_DIRECTORY` fails: no descriptor here is a directory's, so a path that opens is ENOTDIR (it is
opened read-only to find out and closed again, never created or truncated) and any other keeps the
service's errno. `O_EXEC` and `O_SEARCH` are the access mode 3, which the service refuses, EINVAL, as
it does any bit of `oflag` that is none of these. The mode of a file `open`, `openat` or `creat`
creates loses the bits of the file mode creation mask first (`umask`, below).

### The rest of the descriptor functions

Each is its own member; none is linked by a program that does not name it. "Open" is asked of
`_isatty`, which says EBADF of a descriptor that is not open and of no other (`__yalibc_fd_open`).

| Function | Here |
| --- | --- |
| `pread`, `pwrite` | `read` and `write` at an offset: the file offset is noted with `lseek`, moved, and put back. EINVAL for a negative offset, ESPIPE for the console. A file opened with `O_APPEND` takes `pwrite`'s bytes at its end, as its every write does |
| `readv`, `writev` (`sys/uio.h`) | one `read` or `write` for each buffer, stopping at the first that comes short. EINVAL, with nothing transferred, for a count not above zero or past `IOV_MAX` (16) or lengths adding up past `SSIZE_MAX` |
| `posix_close` | `close`; `POSIX_CLOSE_RESTART` changes nothing, no close being interrupted; any other flag is EINVAL with the fd left open |
| `posix_fallocate` | a file that ends before `offset + len` is lengthened to it with zero bytes written at its end, 16 at a time, and the file offset put back. Answers the error number: EINVAL (negative `offset`, `len` not above zero), EFBIG (the sum past an `off_t`), EBADF (not open, or not for writing), ESPIPE (the console), or a failed write's |
| `posix_fadvise` | 0, the advice changing nothing; EINVAL for advice that is none of the six or a negative `len`, EBADF, ESPIPE for the console — the error number, errno left alone |
| `fsync`, `fdatasync`, `sync` | nothing to do, every write having reached the host already: 0, or EBADF |
| `lockf` | 0 for `F_LOCK`, `F_TLOCK`, `F_ULOCK` and `F_TEST`: a lock excludes other processes only, and there are none. EINVAL for another function, EBADF |
| `fcntl` | EBADF first. `F_GETLK` and `F_OFD_GETLK` answer 0 with `l_type` made `F_UNLCK`, and `F_SETLK`, `F_SETLKW`, `F_OFD_SETLK`, `F_OFD_SETLKW` 0, for `lockf`'s reason; `F_GETOWN` 0 and `F_GETOWN_EX` process 0; `F_SETOWN` and `F_SETOWN_EX` EINVAL, there being no process to name; `F_DUPFD`, `F_DUPFD_CLOEXEC`, `F_DUPFD_CLOFORK`, `F_GETFD`, `F_SETFD`, `F_GETFL` and `F_SETFL` ENOSYS — the service keeps no descriptor flags, does not say how a file was opened and cannot duplicate; any other command EINVAL |
| `openat` | `open` for `AT_FDCWD` or an absolute path; any other fd is EBADF where it is not open, else ENOTDIR |
| `umask` (`sys/stat.h`) | answers the mask before and keeps the permission bits of the new one (0 at first); the host's own umask narrows a new file's mode after it |
| `dup`, `dup3`, `pipe`, `pipe2`, `ftruncate`, `truncate` | fail with ENOSYS (XSH 2.3: functionality not supported), after what their pages check first: EBADF for an fd not open or a negative target, EINVAL for `dup3`'s equal pair, a flag that is not the function's or a negative length |
| `dup2` | `fildes2` itself where the two are equal and open, as the page says; otherwise as `dup` |
| `dprintf`, `vdprintf` (`stdio.h`) | `vfprintf` onto a stream of the call's own, written to the fd 32 bytes at a time; a negative answer with EBADF for an fd not open for writing, a negative one among them (which never reaches a memory stream) |
| `fseeko`, `ftello` (`stdio.h`) | `fseek` and `ftell`: `off_t` is `long` |

`fopen` still creates its files with mode 0666 whatever the mask (its member is unchanged).

The stubs take words whatever `int` is (`abi.md` § Stubs), so with a 32-bit `int` an `fd`, a `whence`
or an `oflag` the word cannot hold would reach the service as its low 16 bits — 65537 as stdout. Each
function refuses such an argument instead: EBADF for an `fd`, EINVAL for a `whence` or an `oflag`.
A count past the word's largest positive value, 0x7FFF, asks for 0x7FFF bytes, which is what one
transfer of the service moves (`abi.md` § System calls), so `read` and `write` never answer a
negative count. The rest is the service's: `read` answers 0 at the end of a file, every time; a count
of 0 answers 0 once the fd checks; an fd that is not open, or not open for that direction, is EBADF;
`lseek` to a position below 0, or with another `whence`, is EINVAL and moves nothing, and past the end
is allowed, a write there leaving zeroes between; `lseek` of the console is ESPIPE; `isatty` answers 1
for a terminal, else 0 with ENOTTY (an open fd, a file always) or EBADF; `open` answers the lowest
free fd, EEXIST for `O_CREAT | O_EXCL` where a file is, ENOENT for a missing file without `O_CREAT`,
EINVAL for `O_TRUNC` with `O_RDONLY`, for an access mode of 3 and for `O_EXCL` without `O_CREAT`;
`unlink` removes a name, a file still open at an fd staying readable there until it is closed.

**`_exit`** is the stub itself, as POSIX declares it: `void _exit(int status)` in both `unistd.h` and
`sys/b8stubs.h`, so the two agree at either width of `int`. It was `void _exit(__b8_word)`, which
with a 32-bit `int` is `short` and clashed with POSIX's. An `int` travels low word first (`abi.md`
§ The 32-bit int), so the stub, unchanged, reads the status's low 16 bits where it always did, and the
exit service ends the program with them, a host seeing their low byte; `exit`, `_Exit` and `raise`,
which call it, now pass a 32-bit `int` its whole width. It flushes no stream and calls no `atexit`
function.

**`stdio.h`**'s `fileno(f)` answers a stream's fd — 0, 1 and 2 for the standard streams — and −1
with EBADF for a memory stream, which has none. `fdopen(fd, mode)` makes a stream over an fd already
open, as `fopen` makes one (a buffer of `stream_buffer` bytes from `malloc`, unbuffered when the
heap has none), line-buffered where `_isatty` says the fd is a terminal, starting at the fd's
offset; `w` truncates nothing, and `fclose` closes the fd. Its mode is `r`, `w` or `a`, then `b` and
`+` at most once each in either order; any other is EINVAL, checked before the fd. A negative fd, which
would name a memory stream, is EBADF, as is one `_isatty` answers EBADF for; errno is otherwise left
as it was. What no stub can say is not checked: whether the fd's access mode allows the stream's
(`fdopen(0, "w")` makes a stream whose writes fail), and whether the fd appends — fdopen cannot give
it `O_APPEND` as POSIX's systems do for `a`, so an `a` stream counts its waiting output at the end
(`ftell`), as an fd opened with `O_APPEND` writes it.

Not provided, since no stub serves them: `access`, `faccessat`,
`rmdir`, `mkdir`, `link`, `symlink`, `readlink`, `getcwd`, `chdir`, `fchdir`, the process functions (`fork`, `exec`, `getpid`, …) and `pid_t`; no ENOSYS
stand-in is defined. yalibc's `tests/posix_fd/` tests them, and the port's `arch/bitty8/tests/posix_fd/`
what is the emulator's own: the refused flags, ESPIPE, a count past one transfer, `_exit`'s status at
either width and the four headers included together.

## Clocks and sleeping

POSIX.1-2024's clocks are C over two stubs (`abi.md` § Stubs), each function its own member.
**`time.h`** has `struct timespec` (`tv_sec` a `time_t`, `tv_nsec` a `long`), `clockid_t` (`int`),
`CLOCK_REALTIME` 0, `CLOCK_MONOTONIC` 1 and `CLOCK_PROCESS_CPUTIME_ID` 2, `TIMER_ABSTIME` 1 (Linux's
values), `clock_gettime`, `clock_getres`, `clock_nanosleep` and `nanosleep`, and C17's `timespec_get`
with `TIME_UTC` 1, which POSIX.1-2024, aligned with C17, requires in `time.h` too. **`unistd.h`** has
`sleep`.

| clock | reads | resolution (`clock_getres`) |
| --- | --- | --- |
| `CLOCK_REALTIME` | `_time`, whole seconds since the Epoch, `tv_nsec` 0 | 1 s |
| `CLOCK_MONOTONIC` | `_clock`'s cycles since reset over `__YALIBC_CYCLES_PER_SECOND`, to the nanosecond, rounded down | one cycle, rounded up: 3334 ns on Bitty8 (3333 1/3) |
| `CLOCK_PROCESS_CPUTIME_ID` | the same count, the one process having run since reset | the same |

**The nanoseconds are exact** for any 64-bit count c at a rate r: c = q r + m with m < r, so c 1e9 / r
is q 1e9 + m 1e9 / r — the seconds q = c / r and the nanoseconds m 1e9 / r rounded down, below 1e9.
m 1e9 is below r 1e9, which fits an `unsigned long long` while r is at most 18,446,744,073 (2^64 / 1e9);
a compile-time check holds the port's rate to that, and to 2 at least, so that a cycle is less than a
second. One division gives q, m is c − q r, and a second division the nanoseconds: on Bitty8 a reading
costs some 17 ms of 64-bit arithmetic (5,000 cycles).

**A clock the target cannot read.** `_time` answering −1 and `_clock` answering all ones are their
failures (`sys/none/`'s, which also set ENOSYS): `clock_gettime` and `clock_getres` then answer −1 with
EINVAL, the answer POSIX gives for a clock that is not known — on such a target there is no such
clock — `timespec_get` answers 0, and the sleeps fail as below. `clock_getres` reads the clock once to
know. So −1 is never a calendar time here, as it is not `time`'s: 1969-12-31 23:59:59 reads as a
failure. An unknown clock id is EINVAL, and the timespec is untouched whenever the answer is −1.

**The sleeps.** `clock_nanosleep(clock_id, flags, rqtp, rmtp)` waits on `CLOCK_REALTIME` or
`CLOCK_MONOTONIC` until the clock reads `*rqtp` with `TIMER_ABSTIME` in `flags` (a time passed
returns at once), else for the interval `*rqtp` from the clock's reading now; the other bits of `flags`
are ignored. It answers 0 or an error number and leaves `errno` as it was (a failing stub sets its
own): EINVAL for `tv_nsec` outside [0, 1e9) or a negative `tv_sec` (absolute or not), an unknown clock
id, or a clock the target cannot read; ENOTSUP for `CLOCK_PROCESS_CPUTIME_ID`, which a port's own wait
(below) need not advance. An interval whose end passes the largest `time_t` ends there (`tv_nsec`
999,999,999). `nanosleep(rqtp, rmtp)` is `clock_nanosleep` on `CLOCK_MONOTONIC` with no flags, −1 with
the error in `errno`; `sleep(seconds)` the same for whole seconds, answering 0, or `seconds` where
the clock cannot be read. No signal is delivered while a sleep runs (§ Signals: `raise` alone), so
nothing interrupts one, and `*rmtp`, which POSIX has written only on an interruption, is never
written.

**The wait is a port hook**, `__yalibc_wait_until` (§ Porting), given the clock and the absolute
deadline. The core's reads the stubs until the deadline: on `CLOCK_REALTIME` until `_time` answers
the deadline's second with `tv_nsec` 0, or a later second; on `CLOCK_MONOTONIC` it turns the deadline
once into the first cycle count whose reading is the deadline or later, s r + ⌈ns r / 1e9⌉, and reads
`_clock` until the count gets there — exactly the readings `clock_gettime` makes, with no
conversion in the loop. A deadline past what the count holds (from 61,489,146,912,365 s 172,046,667
ns on Bitty8, some 1.9 million years) is never reached, the count's all ones being the stub's failure:
the wait ends only if `_clock` fails, with EINVAL. Measured by `CLOCK_MONOTONIC`, a sleep waits the
interval or more and overshoots by its own work — the reading it starts from, the deadline's
conversion, one call of `_clock` past it — under four readings: on Bitty8 `nanosleep` of 1 ms takes
about 50 ms. The emulator advances its fixed calendar time by the seconds its cycles make (`abi.md`
§ Stubs), so with a `.time` the two clocks agree. yalibc's `tests/posix_time/` tests them over the
emulator's stubs and over a program's own `_clock`, `_time` and `__yalibc_wait_until`, the none host's
failures among them.

## File status

POSIX.1-2024's `sys/stat.h` is the core's header (`libc/include/sys/stat.h`), its functions C over a
port hook and the stubs (`abi.md` § Stubs), each its own member: `__yalibc_fstat`, `fstat`, `stat` and
`lstat`. It includes `time.h`, as POSIX allows, for `struct timespec` and `time_t`, and defines
**`struct stat`** with every member POSIX requires — `st_dev`, `st_ino`, `st_mode`, `st_nlink`,
`st_uid`, `st_gid`, `st_rdev`, `st_size`, `st_atim`, `st_mtim` and `st_ctim` (each a `struct
timespec`; `st_atime`, `st_mtime` and `st_ctime` name their seconds), `st_blksize`, `st_blocks` —
and their types, each behind a guard of its own as `unistd.h` and `fcntl.h` guard `off_t` and
`mode_t` (yalibc has no `sys/types.h`):

| type | is | bytes, `int` 16 / 32 |
| --- | --- | --- |
| `dev_t`, `mode_t`, `nlink_t`, `uid_t`, `gid_t` | `unsigned int` | 2 / 4 |
| `ino_t` | `unsigned long` | 4 |
| `off_t`, `blkcnt_t` | `long` (`off_t` as `unistd.h` and `fcntl.h` have it) | 4 |
| `blksize_t` | `int` | 2 / 4 |
| `struct stat` | | 62 / 76 |

`S_IFMT` 0170000 and the file types with Linux's values — `S_IFBLK` 060000, `S_IFCHR` 020000,
`S_IFIFO` 010000, `S_IFREG` 0100000, `S_IFDIR` 040000, `S_IFLNK` 0120000, `S_IFSOCK` 0140000 — and
`S_ISBLK`, `S_ISCHR`, `S_ISFIFO`, `S_ISREG`, `S_ISDIR`, `S_ISLNK` and `S_ISSOCK` over a mode;
`S_TYPEISMQ`, `S_TYPEISSEM` and `S_TYPEISSHM`, which are always 0; the permission bits `S_IRWXU` …
`S_IXOTH`, spelled as `fcntl.h` spells them so the two headers can be included together in either
order, and `S_ISUID` 04000, `S_ISGID` 02000 and `S_ISVTX` 01000, which no file here is given.

**`fstat(fd, buf)`** answers 0 with `*buf` written and `errno` as it was, or −1 with `errno` set and
`*buf` untouched: EBADF for an fd that is not open (one past the stubs' word among them). It calls
`__yalibc_fstat`, whose core member learns what the stubs can say:

| the fd | `st_mode` | `st_size` |
| --- | --- | --- |
| a terminal (`_isatty` 1) | `S_IFCHR` \| 0620, 020620 (`crw--w----`, a terminal's on Linux) | 0 |
| not one, `_lseek` failing with ESPIPE (the emulator's console) | `S_IFIFO` \| 0600, 010600 (`prw-------`) | 0 |
| one `_lseek` answers | `S_IFREG` \| 0644, 0100644 (`rw-r--r--`) | the offset of its end |

The size is found by seeking: the offset now (`SEEK_CUR`), the end (`SEEK_END`), then the offset set
back, so the fd's offset is unchanged — at the start, in the middle, at the end or past it. A failure
of the first two answers the stub's error with nothing moved; a failure setting the offset back
answers its error with the offset left at the end. What the stubs cannot know is fixed: `st_dev`,
`st_ino`, `st_uid`, `st_gid` and `st_rdev` 0, `st_nlink` 1, every time 0 s 0 ns (the Epoch),
`st_blksize` 512, and `st_blocks` the 512-byte blocks the size fills, a part-filled last one counted
(0 bytes 0, 1 to 512 bytes 1, 513 2, 0x7FFFFFFF 4,194,304). The size is the file's, not a stream's:
what `fputs` has written into a stream's buffer is not in it until `fflush` or `fclose` writes it.

**`stat(path, buf)`** opens the file for reading through `_open`, takes its `fstat`, and closes it
through `_close`, answering −1 with `errno` from whichever failed — the open's first (ENOENT for a
missing file and for the empty path, as POSIX requires; the sandbox's refusals, `abi.md` § The
sandbox), then `fstat`'s, then the close's — and never leaving an fd open. A file that cannot be
opened for reading has no status here, and a **directory** has none: the open service refuses one
with EISDIR, the root itself (`"."`) among them. **`lstat`** is `stat`: no stub makes or reads a
symbolic link, and the sandbox follows one that stays beneath the root.

**The status is a port hook**, `__yalibc_fstat(int fd, struct stat *st)` (§ Porting): it writes `*st`
and answers 0, or answers an error number with `*st` untouched, and may change `errno`, which `fstat`
restores on success and sets to the error number on failure. A port whose system knows its files'
status supplies its own member of the name, which takes the core's place, and `fstat`, `stat` and
`lstat` all reach it; a program may define its own too.

`chmod`, `fchmod`, `fchmodat`, `mkdir`, `mkdirat`, `mkfifo`, `mkfifoat`, `mknod`, `mknodat`,
`futimens`, `utimensat` and `fstatat` are § Paths'. yalibc's `tests/posix_stat/`
tests them (the headers together at both widths, each `S_IS` macro on each type, a terminal, files
open for reading, writing and appending, a stream's fd, bad fds, `stat` and `lstat`, a program's
own hook), and the port's `arch/bitty8/tests/posix_stat/` what is the emulator's own (the console a
pipe, the sandbox's refusals and directories) and the hook over a program's own failing stubs.

## Paths

POSIX.1-2024's functions on paths and on what a file's status holds, each its own member, so a
program naming none links none and a port (or a program) supplies its own of any (yalibc's
`README.md` § Porting lists the families that go together). The 13 stubs open, close, remove and
rename files and nothing more, so:

| | functions | here |
| --- | --- | --- |
| over the stubs | `access`, `faccessat` | the file opened through `_open` — `O_WRONLY` or `O_RDWR` where `W_OK` is asked, never `O_CREAT` or `O_TRUNC` — and closed. `X_OK` of a file is EACCES: none is executable. A directory (`_open`'s EISDIR) is there and can be read and searched; `W_OK` of one stays EISDIR. Other `amode` bits are EINVAL |
| | `readlink`, `readlinkat` | always -1: EINVAL for a file or directory that is there (none is a symbolic link), else `lstat`'s error |
| | `fstatat`, `unlinkat`, `renameat` (`stdio.h`) | `stat` or `lstat` (`AT_SYMLINK_NOFOLLOW`), `unlink` or `rmdir` (`AT_REMOVEDIR`), `rename` |
| | `mkstemp`, `mkostemp` (`stdlib.h`) | a count in six decimal digits, 000000 on and kept across calls, over the template's `XXXXXX`; `_open` with `O_RDWR | O_CREAT | O_EXCL`, mode 0600; a name taken is passed over, `TMP_MAX` names a call. `mkostemp` takes `O_APPEND` (which reaches the stub), `O_CLOEXEC`, `O_SYNC`, `O_DSYNC`, `O_RSYNC` (which ask what is already so); another flag, or a template not ending in `XXXXXX`, is EINVAL |
| | `realpath` (`stdlib.h`) | the path made plain from the name alone — `.` and empty components dropped, `..` taking the component before it, which must be a directory — then asked of `stat`; a relative name starts at `getcwd`'s answer. In `resolved_name`, or `PATH_MAX` bytes from `malloc`. ENAMETOOLONG past `PATH_MAX - 1` characters |
| ENOSYS | `chdir`, `fchdir`, `getcwd` | no working directory is kept or told |
| | `link`, `linkat`, `symlink`, `symlinkat` | no stub makes a link |
| | `rmdir`, `mkdir`, `mkdirat`, `mkdtemp`, `mkfifo`, `mkfifoat`, `mknod`, `mknodat` | no stub makes or removes a directory, a FIFO or a special file |
| | `chown`, `fchown`, `lchown`, `fchownat`, `chmod`, `fchmod`, `fchmodat` | no stub sets an owner, a group or a mode |
| | `utimensat`, `futimens`, `utimes` (`sys/time.h`, with `struct timeval`) | no stub sets a time |
| | `statvfs`, `fstatvfs` (`sys/statvfs.h`, with `struct statvfs`, `ST_RDONLY`, `ST_NOSUID`) | no stub tells of a file system |

The failing ones answer -1 (`getcwd` and `mkdtemp` a null pointer) with errno ENOSYS — XSH 2.3's
"Functionality not supported", no error of their own pages being true here — and write nothing.

**The `*at` rule** (`__yalibc_atpath`, shared by `faccessat`, `fstatat`, `readlinkat`, `renameat` and
`unlinkat`): with `AT_FDCWD`, or an absolute path whatever the descriptor, the function is the one
without a descriptor; a relative path at any other descriptor would start at its directory, and none
here is one — EBADF for a descriptor that is not open (`fstat`'s answer), ENOTDIR for one that is. A
flag the function does not define is EINVAL, told first. `AT_EACCESS` changes nothing, the effective
IDs being the real ones.

**On Bitty8** the sandbox refuses an absolute path with EACCES and `getcwd` fails, so `realpath`
answers no path: EACCES for an absolute name, ENOSYS for a relative one. Its own work is tested over
a program's `stat` and `getcwd` (`tests/posix_path/ppath_realpath.c`), as a port's would serve it.

yalibc's `tests/posix_path/` tests them: every failing function's answer, errno and untouched buffer;
`access` and `faccessat` over files, a directory, missing names and every `amode`; `readlink` and the
`*at` forms with `AT_FDCWD`, open and unopened descriptors and bad flags, the files left as they
should be; `mkstemp` and `mkostemp` (names, a name taken, bad templates and flags, appending, the
files made); `realpath`. The port's `arch/bitty8/tests/posix_path/` holds the sandbox's absolute
paths.

## Regular expressions

`regex.h` is yalibc's own, written from POSIX.1-2024 alone (XBD Chapter 9 and the `regcomp` page). The
flags and error codes have Linux's values (`REG_EXTENDED` 1, `REG_ICASE` 2, `REG_NEWLINE` 4,
`REG_NOSUB` 8; `REG_NOTBOL` 1, `REG_NOTEOL` 2; `REG_NOMATCH` 1 to `REG_BADRPT` 13), and
`REG_MINIMAL`, which POSIX.1-2024 added and Linux lacks, takes the next bit, 16. `regoff_t` is
`ssize_t`'s type, `regex_t` holds `re_nsub` and a pointer to the compiled program, and `limits.h`
gains `RE_DUP_MAX`, 255. `regcomp`, `regexec`, `regerror` and `regfree` are each a member, over two
internal ones, `__yalibc_re_vm` and `__yalibc_re_bt` (the two matchers below); `regcomp` links `ctype.h`,
`wctype` and the allocator, so a program calling none of them links what it did before them.

**`regcomp(preg, pattern, cflags)`** compiles a basic regular expression (BRE) or, with
`REG_EXTENDED`, an extended one (ERE), without recursion: an open subexpression is a frame on a heap
stack, and a repetition is code put around its atom. The grammars are XBD 9.3 and 9.4's: ordinary
characters, `.`, bracket expressions, `^` and `$`, subexpressions (`\(…\)`, `(…)`), back-references
`\1` to `\9`, `*`, and in an ERE `+`, `?`, `{m,n}` and `|`, in a BRE `\{m,n\}` and `\|`, with `\+` and
`\?`, which POSIX.1-2024 lets an implementation read either way, the operators. A repetition followed
by `?` in an ERE (`*?`, `+?`, `??`, `{m,n}?`, POSIX.1-2024's minimal repetitions) takes the shortest
match, the null one included; under `REG_MINIMAL` every repetition is minimal and a following `?`
makes it longest again. A bracket expression is a set of bytes: ranges by byte value (the "C"
locale's collation; one out of order is `REG_ERANGE`, as is a range with a class at either end), `^`
first negating it, `]` first and `-` first or last standing for themselves, the twelve classes of
`wctype` by name (`[:alpha:]` …; another name is `REG_ECTYPE`), and `[.c.]` and `[=c=]` the one byte
`c` — the "C" locale has no collating element of more than one byte, so a longer one, `[.space.]`
too, is `REG_ECOLLATE`. `REG_ICASE` puts each letter's other case into a set and compares letters,
and what a back-reference repeats, folded. `REG_NEWLINE` keeps `.` and a negated set from '\n' and
makes `^` match after a '\n' and `$` before one. `REG_NOSUB` makes `regexec` look for any match and
store none. `re_nsub` is the number of subexpressions. Each error has XBD's code: an unclosed `[`
`REG_EBRACK`, an unbalanced `\(` or `\)` (or an ERE's unclosed `(`) `REG_EPAREN`, an unclosed `\{` or
`{` `REG_EBRACE`, a bad count `REG_BADBR`, a back-reference to a subexpression not yet closed or past
`re_nsub` `REG_ESUBREG`, a trailing `\` `REG_EESCAPE`, a repetition with nothing to repeat in an ERE
`REG_BADRPT`; `REG_BADPAT` is never answered. On an error nothing is left allocated.

**`regexec(preg, string, nmatch, pmatch, eflags)`** finds the leftmost match and, of those starting
there, the one XBD 9.1 and the `regexec` page ask for, into `pmatch[0]`, and subexpression `i`'s part
of it into `pmatch[i]` (−1 and −1 for one that took no part, and for `i` past `re_nsub`); with
`REG_NOSUB` or `nmatch` 0, `pmatch` is not touched and may be NULL. `REG_NOTBOL` and `REG_NOTEOL` keep
`^` from the string's start and `$` from its end (with `REG_NEWLINE` they still match at a '\n').
The match chosen:

- the whole match is the longest (leftmost-longest), unless minimal repetitions decide first;
- each subexpression, from left to right, is the longest the ones before it and the whole match
  allow, the earlier start first (`(a|ab)(c|bcd)(d*)` on "abcd" gives (0,4) (0,2) (2,3) (3,4));
- a repeated subexpression reports its last iteration, its iterations each the longest from left to
  right (`(a{1,2}){2}` on "aaa" gives \1 (2,3)), and a subexpression within it that took no part in
  the last iteration −1 (`((a)|b)*` on "ab" gives \2 −1); an iteration matches null only when that is
  the only match (XBD 9.3.6: `\(a*\)*` on "b" gives \1 (0,0), `(a|)*` on "aa" (1,2));
- a minimal repetition is the shortest the whole match allows, before the length of what holds it
  (9.1's `(.*?).*` on "abcdef" gives \1 empty, 9.4.6's `.*?c` stops at the first c); a repeated
  subexpression whose body holds one compares its iterations from the first (the mirror rule), each by
  its own parts in order, so the first iteration's minimal parts are the shortest, then the second's:
  `((a{1,2}?)b?)*` on "aaab" takes "a", "a", "ab"; a minimal repetition of a greedy body takes the
  shortest span and in it the longest iterations (`(a*b*)*?c` on "abc" gives \1 (0,2)).

Both matchers compare matches by one list of keys `regcomp` makes from the pattern (`src/regex/__regex.h`
explains it): each names a record — a subexpression, a repetition's span, the body of a repetition —
and compares its start, its end, its span or its iterations' history.

**Two matchers.** A pattern without a back-reference runs on a **state machine** (`__yalibc_re_vm`): every
way through the program followed at once, a byte at a time, one partial match a state, the better of
two kept when they meet (the key list guarantees the better now is the better whatever follows), so its
time is linear in the string's length. A pattern with a back-reference runs on a **backtracker**
(`__yalibc_re_bt`): every match from each starting position in turn, the best kept, over an explicit
stack, so the C stack holds one fixed frame however long the pattern or the string. Neither recurses.
Both answer the same for every pattern the state machine can run, and the state machine hands a
pattern too big for its tables to the backtracker.

**Bounds.** Each is a constant in `__regex.h`, and past each the answer is `REG_ESPACE`, as it is when
`malloc` fails:

| bound | value | past it |
| --- | --- | --- |
| a compiled program | 8192 bytes | `regcomp` answers `REG_ESPACE` (no 256-byte pattern without repetition copies reaches it, XBD 9.2's least) |
| the state machine's two tables of slots | 8192 values, 2 × states × (2 records + 2 + histories) | the backtracker is asked instead |
| the state machine's tables of order (a body holding a minimal repetition) | 262144 bytes, 2 × histories × (states + 1)², and each table within half of what `size_t` counts — 32767 bytes with Bitty8's 16-bit `size_t` | the backtracker is asked instead |
| the backtracker's stack | 1024 entries (from 32, grown by `realloc`) | `regexec` answers `REG_ESPACE` |
| the backtracker's steps | 1000000 (an instruction run or an entry taken back) | `regexec` answers `REG_ESPACE` (`(a*)*b` on 16 a's) |
| a string's length | what `regoff_t` holds | `regexec` answers `REG_ESPACE` |

So a pattern without a back-reference is refused only when the backtracker cannot run it either. The
memory per `regexec`, all of it from `malloc` and given back before it returns: for the state
machine the two tables of slots, a rank per state, four 16-bit numbers per instruction and a few
bytes per state, and under the mirror rule the tables of order and a copy of the slots per iteration
ended at one position; for the backtracker its stack and the histories' nodes, no more of them than
the stack's entries.

**Undefined forms**, as yalibc reads them: `a**` and `a{1}{2}` repeat the repetition; an ERE repetition
first, or after `(`, `|`, `^` or `$`, is `REG_BADRPT`; a BRE `*` first, or after `\(`, `^` or `\|`, is
the character, and a BRE `\{` there is `REG_BADRPT`; `a{,2}` and `a{3,2}` are `REG_BADBR`; a BRE `^` is
an anchor only at a branch's start and `$` only at its end, else the character, and an ERE `a^b` is
valid and matches nothing; the empty pattern, `()`, `(|a)` and `a|` are valid (an empty alternative
matches null); a backslash before an ordinary character is the character; an ERE `)` with no `(` is the
character (XBD 9.4.3); back-references are accepted in an ERE too; one to a subexpression that took no
part does not match. **`regerror(errcode, preg, errbuf, errbuf_size)`** answers the bytes the message
takes with its NUL and writes it, cut to `errbuf_size` − 1 bytes and a NUL, writing nothing when
`errbuf_size` is 0 (`errbuf` may then be NULL); 0 is "Success" and a code of no meaning "Unknown
error". **`regfree`** gives back what `regcomp` took and leaves `errno` alone, as POSIX.1-2024 asks.

## C11's additions

What C11 added to the library (N1570 Foreword p6), as C17 reads it, beside what other sections give
(`timespec_get`, § Clocks and sleeping). The headers declare each name only to a program read as C11
or later (`__STDC_VERSION__ >= 201112L`, b8cc's default C17; `docs/cc.md` § C17), so a `-std=c99`
program sees the headers as C99 wrote them and may use the names as its own; the library itself is
built as C17 either way, and its members are the same whichever edition reads the headers.

- **`stdalign.h`**: `alignas` and `alignof` are `_Alignas` and `_Alignof`, `__alignas_is_defined` and
  `__alignof_is_defined` 1. Every alignment is 1 (`abi.md` § Data types). **`stdnoreturn.h`**:
  `noreturn` is `_Noreturn`. Both are C11's headers and spell their keywords in any edition.
- **`assert.h`**'s `static_assert` is `_Static_assert`, whatever `NDEBUG` says. **`stddef.h`**'s
  `max_align_t` is `long double`, of alignment 1, as every type is.
- **`float.h`**: `FLT_DECIMAL_DIG` 9, `DBL_DECIMAL_DIG` and `LDBL_DECIMAL_DIG` 17 (ceil(1 + p log10 2)
  for p bits of significand), `*_HAS_SUBNORM` 1, `FLT_TRUE_MIN` 1.40129846e-45F (2^-149) and
  `DBL_TRUE_MIN` and `LDBL_TRUE_MIN` 4.9406564584124654e-324 (2^-1074), each from the compiler's
  `__*_DECIMAL_DIG__`, `__*_HAS_DENORM__` and `__*_DENORM_MIN__`; under `-mdouble=32` the `DBL_` and
  `LDBL_` ones are `FLT_`'s.
- **`_Noreturn`** is on `exit`, `_Exit`, `abort` and `quick_exit` (`stdlib.h`), `longjmp` (`setjmp.h`),
  `_exit` (`unistd.h`) and the stubs `_exit` and `_abort` (`sys/b8stubs.h`), so a `_Noreturn` function
  ending in a call of one draws no warning. It changes no code (`docs/cc.md` § C17).
- **`gets`** is declared to a `-std=c99` program alone: C11 removed it. Its member stays.
- **`fopen`'s and `freopen`'s `x`** (§7.21.5.3p5): "wx", "wbx", "w+x", "w+bx" and "wb+x" open with
  `O_EXCL`, so a file already there is EEXIST and is left as it was. A mode C11 does not name is read
  the same way: `x` may stand anywhere after the first letter, makes "ax" and "a+x" exclusive too, and
  is let pass on `r`, which creates nothing.
- **`aligned_alloc(alignment, size)`** (§7.22.3.1 as DR 460 left it): an alignment of 1 is `malloc`'s
  and any other power of two `posix_memalign`'s (§ Memory allocation); `size` need not be a multiple of
  it. An alignment that is not a power of two, 0 among them, is one this library does not support: a
  null pointer with `errno` EINVAL. No room is a null pointer with ENOMEM.
- **`at_quick_exit(func)`** registers up to 32 functions, as §7.22.4.3 asks at least, and refuses the
  33rd with 1; the list is apart from `atexit`'s. **`quick_exit(status)`** calls them the last first, a
  function one of them registers next, then ends the program as `_Exit` does: no `atexit` function
  runs, no stream is flushed or closed, and the status is `status`'s. A program that registers nothing
  links neither list.

They are tested in yalibc's `tests/c11/` at C17, and in `tests_libc_c11.sysl` under `-std=c99` and for
the warnings the `_Noreturn` declarations keep away.

## Unicode characters

C11's `uchar.h` (§7.28) converts between the multibyte encoding and UTF-16 (`char16_t`) and UTF-32
(`char32_t`). `char16_t` is `uint_least16_t` and `char32_t` `uint_least32_t` (§7.28p2), written in the
header as `stdint.h` writes them, so that `uchar.h` declares none of `stdint.h`'s names; `size_t` and
`mbstate_t` are `wchar.h`'s, guarded so that either header, and `stdio.h`, may come first. The header
asks nothing of the compiler: no `__CHAR16_TYPE__`, no `u""` literals, and `__STDC_UTF_16__` and
`__STDC_UTF_32__` are left undefined (§6.10.8.2: they are the compiler's).

The multibyte encoding is § Multibyte and wide characters' UTF-8 of one to three bytes, U+0000 to
U+FFFF but the surrogates, and the four functions are members of their own over `wchar.h`'s, so there
is one decoder and one encoder:

- **`mbrtoc16`** and **`mbrtoc32`** are `mbrtowc` with the character stored as a `char16_t` or a
  `char32_t`: the same answers (0 for a null character, the bytes read, `(size_t)-2` for a character
  cut short, kept in `*ps`, `(size_t)-1` with EILSEQ for bytes that are no character), nothing stored
  through a null pointer or for a null `s`, and a state of each function's own for a null `ps`. Every
  character the encoding has is one `char16_t`, so `mbrtoc16` never answers `(size_t)-3`, and a
  four-byte sequence, F0-F4, is EILSEQ as it is to `mbrtowc`.
- **`c32rtomb`** is `wcrtomb` for a `char32_t` below U+10000; a surrogate and anything past U+FFFF are
  EILSEQ, nothing written. A null `s` answers 1, whatever the character.
- **`c16rtomb`** takes a high surrogate D800-DBFF as C17's DR 488 reads §7.28.1.2: a `char16_t` that
  completes no character stores nothing and answers 0, the surrogate marked in `*ps` (which `mbsinit`
  then reports not initial). What follows it is EILSEQ and leaves `*ps` initial: its low partner
  would complete a character past U+FFFF, which the encoding does not have, and anything else leaves
  it unpaired. A low surrogate with no high one before it is EILSEQ. A null `s` is a null character:
  1 from the initial state, EILSEQ after a high surrogate. A null `ps` is the function's own state.

A program using none of the four links the same bytes as before. They are tested in yalibc's
`tests/uchar/`: each length at its ends and either side of the surrogates, the ill-formed sequences,
characters cut across calls, the null pointers, the functions' own states, every surrogate through
`c16rtomb`, and every value below U+10000 round-tripped both ways.

## Threads

`threads.h` (C11 §7.26, as C17 words it) serves the one thread a Bitty8 program has. No function
starts another, so whatever needs a second thread to happen never does, and each function answers
as C asks where the caller is the only thread there will ever be. Each of the 25 functions is its
own member; a program calling none links none. The header includes `time.h` and is usable as
`__STDC_NO_THREADS__` stands (b8cc still defines it, `docs/cc.md` § C17; nothing in the header reads
it).

- **Types.** `thrd_t`, `tss_t` and `cnd_t` are `unsigned char`; `mtx_t` is a structure of its type
  and a lock count (`unsigned int`); `once_flag` a structure of one byte, `ONCE_FLAG_INIT` `{ 0 }`.
  `thrd_success` 0, `thrd_busy` 1, `thrd_error` 2, `thrd_nomem` 3, `thrd_timedout` 4; `mtx_plain` 0,
  `mtx_recursive` 1, `mtx_timed` 2. `TSS_DTOR_ITERATIONS` is 4. `thread_local` is `_Thread_local`,
  which b8cc does not yet take: no member uses it, and a program that does is refused by the
  compiler, not the header.
- **Threads.** `thrd_create` answers `thrd_error` (not `thrd_nomem`: memory is not the reason), its
  function never called. `thrd_current` answers 1, `thrd_equal` compares. `thrd_join` and
  `thrd_detach` answer `thrd_error` for any id. `thrd_yield` returns. `thrd_sleep` is
  `clock_nanosleep`'s wait on `CLOCK_MONOTONIC` (§ Clocks and sleeping): 0, or -2 for a duration it
  refuses; nothing interrupts it, so -1 never comes and `*remaining` is never written. `errno` is
  left alone.
- **`thrd_exit(res)`** runs the destructors of thread-specific storage and ends the program as
  `exit(EXIT_SUCCESS)` does: C17 §7.26.5.5p4 makes the end of the last thread such an exit, so the
  status is 0 whatever `res` is, the `atexit` functions run and the streams are flushed. `exit` and
  a return from `main` run no destructor.
- **Mutexes.** `mtx_init` takes the four types C names and refuses any other with `thrd_error`. A
  mutex its thread holds is locked again only if it is recursive, a step of its count (`thrd_error`
  past `UINT_MAX`); one not recursive can never be unlocked by anyone else, so `mtx_lock` answers
  `thrd_error` at once (C leaves the relock undefined) and `mtx_trylock` `thrd_busy`. `mtx_timedlock`
  on such a mutex waits for the `TIME_UTC` time (`clock_nanosleep` on `CLOCK_REALTIME`, whole
  seconds; a time passed returns at once) and answers `thrd_timedout`; it refuses a type without
  `mtx_timed` with `thrd_error`. `mtx_unlock` of a mutex not locked answers `thrd_error`.
  `mtx_destroy` leaves the mutex unlocked.
- **Condition variables.** `cnd_init`, `cnd_signal` and `cnd_broadcast` answer `thrd_success`: no
  thread waits. `cnd_wait` answers `thrd_error` at once, the mutex as it was: no other thread could
  ever signal. `cnd_timedwait` unlocks the mutex however many times it is held, waits for the time as
  `mtx_timedlock` does, holds it as many times again and answers `thrd_timedout`; a mutex not locked
  or a time `clock_nanosleep` refuses answers `thrd_error`.
- **`call_once`** marks the flag and then calls the function, so a call with the same flag from
  within it calls nothing.
- **Thread-specific storage.** 8 keys at once, in the table `__yalibc_tss` (a value and a destructor
  each); `tss_create` makes the lowest free one and refuses a ninth with `thrd_error`. `tss_delete`
  drops a key and its value, the destructor not called; `tss_get` of a key that does not exist
  answers null and `tss_set` `thrd_error`. At `thrd_exit` each key with a destructor and a non-null
  value, lowest first, has its value made null and its destructor called with the old one, in rounds
  while any is called, 4 at most. The first key made hands `thrd_exit` the rounds through a hook, so
  a program calling `thrd_exit` without making a key links no table.

They are tested in yalibc's `tests/threads/` (9 programs). `thread_local` there is tested by its
spelling; an object declared with it was compiled and run with host clang against this header.

## The floating-point environment

`fenv.h` (C17 §7.6) describes the arithmetic Bitty8 has: the runtime's soft float (`runtime.md`
§ Soft float) rounds to nearest, ties to even, always, and records no exception. So the header
defines `FE_TONEAREST` (0) and none of `FE_DOWNWARD`, `FE_UPWARD` and `FE_TOWARDZERO`, and no
exception macro at all — §7.6p6 defines `FE_DIVBYZERO`, `FE_INEXACT`, `FE_INVALID`, `FE_OVERFLOW`
and `FE_UNDERFLOW` each only where these functions support it — so `FE_ALL_EXCEPT` is 0, and `#if
defined(FE_INEXACT)` is how a program asks. `fenv_t` and `fexcept_t` are a byte each; `FE_DFL_ENV`
points at `__yalibc_fe_dfl_env`, the one environment, which a program starts in.

- **Exceptions.** `feclearexcept`, `feraiseexcept` and `fesetexceptflag` answer 0 for an argument of
  0 (`FE_ALL_EXCEPT`): nothing to clear, raise or set. Any other argument names no supported
  exception and is refused (1). `fegetexceptflag` stores the empty state for 0 and leaves `*flagp`
  alone when it refuses; `fetestexcept` answers 0 for every argument.
- **Rounding.** `fegetround` answers `FE_TONEAREST`; `fesetround(FE_TONEAREST)` answers 0 and any
  other value 1, the direction unchanged. `FLT_ROUNDS` stays 1 (§5.2.4.2.2p8).
- **The environment.** `fegetenv`, `feholdexcept` (non-stop mode is the only mode, so it is always
  installed), `fesetenv` and `feupdateenv` answer 0, for an environment either of the first two
  stored and for `FE_DFL_ENV`.
- **`#pragma STDC FENV_ACCESS`** is accepted and, b8cc dropping every pragma (`cc.md`), changes
  nothing: with no other mode and no flag there is nothing for a fold to disturb.

`math_errhandling` stays `MATH_ERRNO` (§ Range errors). A rounding mode and the five flags in the
soft float itself, with b8cc honouring `FENV_ACCESS`, would make this header full; that is not done.
The members are one portable C file each, and tested in yalibc's `tests/fenv/` (4 programs) and, the
same programs over host clang, in `tests/fenvhost/` (§ Testing).

## Text and messages

POSIX.1-2024's headers for converting, translating and reporting text, over a system with no
catalogs, no console apart from the standard streams and no logger: every function links, and what
has nothing to work on answers as its page allows. 24 members (`libc_text_sources`), one portable C
file each.

- **`iconv.h`.** `iconv_open` knows UTF-8, ASCII (also `US-ASCII` and `ANSI_X3.4-1968`),
  ISO-8859-1, UTF-16BE, UTF-16LE, UTF-32BE and UTF-32LE, in either case, and `""`, the locale's
  codeset, which is UTF-8; any other name — one with a `//` suffix among them — is refused with
  EINVAL. A descriptor is a number naming the two codesets, so it takes no memory and no slot, and
  `iconv_close` and `iconv` refuse one `iconv_open` did not answer with EBADF. `iconv` converts
  through the code point: a character the target does not hold becomes `?` and is counted in the
  answer; a sequence that is no character (an overlong form, a surrogate, a value past U+10FFFF, an
  ASCII byte above 0x7F) stops with EILSEQ after what came before it was converted, no room with
  E2BIG, and input ending within a character with EINVAL. No codeset has a shift state, so a null
  `inbuf` answers 0.
- **`libintl.h`.** No catalog is ever found, so `gettext`, `dgettext` and `dcgettext` answer the
  very `msgid`, and `ngettext`, `dngettext` and `dcngettext` `msgid` for an `n` of 1 and
  `msgid_plural` for any other, errno unchanged. `textdomain` starts at `"messages"`, keeps a name of
  up to `TEXTDOMAIN_MAX` bytes (EINVAL past it, the domain kept) and goes back to `"messages"` for an
  empty one. `bindtextdomain` and `bind_textdomain_codeset` keep a directory (`/usr/share/locale`
  until bound) and a codeset for each domain in memory from `malloc` (`__yalibc_bind`), answering a
  null pointer with ENOMEM where there is none, the binding before kept. The six `_l` forms are not
  provided.
- **`nl_types.h`.** There are no message catalogs: `catopen` answers `(nl_catd)-1` with ENOSYS,
  `catgets` the default string it was given with EBADF, and `catclose` -1 with EBADF. `nl_item` is
  `int`.
- **`monetary.h`.** `strfmon` formats for the "C" locale (`__yalibc_vstrfmon`): no currency symbol,
  `.` and two digits unless `.right` says otherwise, `-` before a negative value or parentheses for
  `(`, `#left` filled with the `=f` character, the field width padding at the left or, for `-`, the
  right; `^` and `!` change nothing. A result that with its NUL exceeds `maxsize` answers -1 with
  E2BIG, a conversion that is none -1 with EINVAL. `strfmon_l` is not provided.
- **`fmtmsg.h`.** `fmtmsg` writes `label: SEVERITY: text` and `TO FIX: action tag` to descriptor 2
  for `MM_PRINT`, leaving out each null component with its separator, and the components `MSGVERB`
  names where it names only keywords. There is no console: `MM_CONSOLE` answers `MM_NOCON`, with
  `MM_PRINT` after the message is written; a message that cannot be written answers `MM_NOMSG`, and
  `MM_NOTOK` where the console was asked for too.
- **`syslog.h`.** There is no system logger: `syslog` discards a message unless `openlog` gave
  `LOG_CONS`, and then writes `ident: message` and a newline to descriptor 2 — no prefix for a null
  `ident`, the newline not doubled, `%m` the message of the errno it was called with, errno left
  alone. The format is cut at 126 bytes and the message at 254. `setlogmask` keeps the mask of
  priorities (all of them at the start); `closelog` leaves `openlog`'s settings (`__yalibc_log`).
  `LOG_PID` writes no process ID.

They are tested in yalibc's `tests/posix_text/` (10 programs), each line a program prints ending in
`|` (`tests/text_prelude.h`), so that no expected line ends in a space.

## Configuration

A sysroot is built for one **configuration** (`cc.md` § The sysroot): the target's `int`, `double`
and plain `char`, the peephole pass, the system stubs and the library's tunables. `b8cc --make-sysroot DIR`
takes it from the defaults, then a `--config FILE`, then the command line in its order: `-O0`/`-O1`,
`-fsigned-char`/`-funsigned-char`, `-mint16`/`-mint32`, `-mdouble=32`/`-mdouble=64`, `--host emu|none` and `-D key=value`. **An
option beats the file wherever it stands, and of two options the later wins** (`-D int=32 -mint16`
is a 16-bit `int`).

**The file** is lines of `key = value`, blank lines, and whole-line comments starting `#` or `//` —
a flat subset of HOCON, so a HOCON reader reads it too. Blanks around the key and the value are
dropped. A value is a decimal number (leading zeros are decimal), a `0x` hexadecimal one, or one of a
key's words. Every key may be given once; an unknown key, a second setting of one, a line with no
`=`, a value that is not a number and a number out of its range are refused with the file, the line
and the reason (`s.conf:3: 'bufsiz' is set again (first at line 1)`; `-D 'fopen_max=2': 'fopen_max'
must be 3 to 255 (stdin, stdout and stderr take three slots of the table), not 2`), and nothing is
written. An empty file is the defaults.

| Key | Default | Range | What it is |
| --- | --- | --- | --- |
| `optimize` | 1 | 0, 1 | `libc.b8a` with the peephole pass (`-O1`) or without (`-O0`) |
| `int` | 16 | 16, 32 | `int`'s width (`-mint32`, `abi.md` § The 32-bit int) |
| `double` | 64 | 32, 64 | `double`'s and `long double`'s width (`-mdouble=32`, § The 32-bit double) |
| `math` | exact | exact, small | the double transcendental functions' tier (`-mmath=small`, § The small math tier); none under `-mdouble=32` |
| `char` | unsigned | signed, unsigned | plain `char` as the library is compiled (`-fsigned-char`) |
| `host` | emu | emu, none | the stubs of `libb8host.b8a` (`abi.md` § Stubs, § The none host) |
| `fopen_max` | 8 | 3–255 | `FOPEN_MAX`, the stream table's slots; stdin, stdout and stderr take three |
| `bufsiz` | 256 | 1–32767 | `BUFSIZ`, the buffer `setbuf` is handed; below C99's 256 only by choice |
| `filename_max` | 128 | 2–32767 | `FILENAME_MAX`; the emulator's paths stay at most 127 bytes whatever it says |
| `stream_buffer` | 128 | 1–8192 | the bytes of stdin's and stdout's static buffers and each `fopen`'s from `malloc` (§ Buffering) |
| `sink_buffer` | 32 | 1–1024 | the bytes `fprintf` gathers on its stack before putting them on a stream |
| `sbrk_margin` | 256 | 0–32767 | the room the emulator's `_sbrk` keeps below SP |
| `heap_top` | 0xF000 | 0–0xFFFF | the end of `--host none`'s heap, which `_sbrk` never passes |

`RAND_MAX` is not a key: it is the 15 bits `rand`'s 16-bit state gives (§ Pseudo-random numbers).
`sbrk_margin` is read only by the emulator's stubs and `heap_top` only by `none`'s; both are kept in
every configuration, so a `sysroot.conf` always holds every key — but `math`, which it holds only
when it is `small`, so an exact sysroot's files are what they were before the key.

**What the sysroot records.** `DIR/sysroot.conf` is every setting, one a line in the table's order
(`heap_top` in four hexadecimal digits); `b8cc --make-sysroot OTHER --config DIR/sysroot.conf`
builds the same sysroot byte for byte. `DIR/include/b8config.h` is the same as macros,
`__B8_CONFIG_OPTIMIZE`, `__B8_CONFIG_INT`, `__B8_CONFIG_DOUBLE`, `__B8_CONFIG_CHAR_SIGNED`, `__B8_CONFIG_HOST_NONE` and
`__B8_CONFIG_<KEY>` for each tunable; the library's sources read `stream_buffer` and `sink_buffer`
from it (`__B8_BUF` and `__SINK_BUFFER` in `__stdio.h`), and `FOPEN_MAX` and `BUFSIZ` from
`stdio.h`, where they are written in.

**Headers and library agree.** The headers are generated with the library from one configuration,
and `b8cc --sysroot DIR` takes both from `DIR`. What could tell them apart across the API boundary:

- **`int`**: every written-in limit and type. `b8config.h`, which each written-in header includes,
  stops a unit compiled for the other `int` with `#error "this sysroot is built for a 16-bit int:
  …"`, and an object compiled with `-mint32` will not link with a 16-bit library
  (`__b8_abi_int32`, `abi.md` § The 32-bit int).
- **`double`**: every floating function's argument and result. `b8config.h` stops a unit compiled for
  the other `double` the same way, and an object compiled with `-mdouble=32` will not link with a
  binary64 library (`__b8_abi_double32`, § The 32-bit double).
- **`math`**: nothing crosses the boundary — `sin` is called the same way in either tier — but which
  library a program gets is marked as `double` is, so a choice is never silently lost: the small tier's
  `b8config.h` defines `__B8_CONFIG_MATH_SMALL` and stops a unit not compiled with `-mmath=small` (which
  predefines `__B8_MATH_SMALL__`) with `#error "this sysroot is built for the small math tier: …"`, and
  an object compiled with it will not link with an exact library (`__b8_math_small`).
- **`FILE`**: its layout does not depend on any tunable — `buf` is a pointer and `size` a field — so
  a stream is the same object to every unit. `FOPEN_MAX` sizes only the table the library defines;
  a unit reaches `stdin`, `stdout` and `stderr`, slots 0 to 2, which every table has.
- **`BUFSIZ`**: `setbuf` takes the caller's buffer to be the library's `BUFSIZ` bytes, so a unit
  compiled against another sysroot's smaller `BUFSIZ` would hand it too little. This is the one value
  whose meaning crosses the boundary, and it is not marked: a unit is compiled with the `include/`
  of the sysroot it links, which `--sysroot` gives together. A unit that must not depend on it calls
  `setvbuf` with its own size.
- `filename_max`, `stream_buffer`, `sink_buffer`, `sbrk_margin` and `heap_top` are the library's or
  the stubs' alone; plain `char` is the unit's, the library being right under either.

The suite holds every key at its least and greatest and one past each, the refusals, the order of
the file and the options, the headers' text for the default and another configuration, the members
each tunable reaches, programs under a small configuration (`fopen_max` 3, `bufsiz` 16, an 8-byte
stream buffer, a one-byte sink), a large one, the least and the greatest held to host clang's
outcome, captured once, for the default target, `-mint32` and `-fsigned-char`, and `sysroot.conf` rebuilding its sysroot.

### What POSIX asks of a program: `sysconf`, `pathconf`, `fpathconf`, `confstr`

`unistd.h` claims POSIX.1-2024 (`_POSIX_VERSION`, `_POSIX2_VERSION` 202405L) but not XSI: XSI's least
`PATH_MAX` is 1024, yalibc's 256, so `_XOPEN_VERSION` and the `_XOPEN_` options are absent and
`sysconf` answers -1 for them. A mandatory option is 202405L (or above zero where its page asks only
that); an optional one is 202405L where its functions work — `_POSIX_ADVISORY_INFO`, `_POSIX_CPUTIME`,
`_POSIX_FSYNC`, `_POSIX_SYNCHRONIZED_IO` — and `_POSIX_ASYNC_IO` 1; one whose functions can only fail
is 0 and `sysconf` answers -1 for it. `limits.h`: `PATH_MAX` 256, `NAME_MAX` 255, `NGROUPS_MAX` 8,
`sysconf`'s `_SC_STREAM_MAX` = `FOPEN_MAX`; no `PTHREAD_THREADS_MAX` or `TIMER_MAX`, -1 from `sysconf`. `sysconf`
(`libc/src/unistd/sysconf.c`, one table) answers `_SC_CLK_TCK` 100, `_SC_PAGESIZE` 256, `_SC_NSIG` 40,
and -1 with `EINVAL` for a name of no variable. `pathconf` and `fpathconf` answer every file the same
(`__yalibc_pathconf`'s table) once `stat` or `fstat` finds it — -1 with its errno where it does not, -1
with `EINVAL` for a name of no variable. `confstr`'s `_CS_PATH` is `/bin:/usr/bin`; the threads flags,
the environment and the width-restricted environments are empty, and a programming environment's flags
have no value (0, `errno` unchanged: `int` is narrower than ILP32's). The types of `sys/types.h` are
under `__YALIBC_<TYPE>` guards in every header that declares one too — `intptr_t` in `stdint.h` and
`unistd.h`. Tested by `libc/tests/posix_conf/` (every name, the edges) and `libc/tests/posix_types/`
(each header alone and together, the values).

## Size budget

Target sizes: `crt0` under 64 bytes, `string.h` complete under 1324 bytes, `printf` under 2176
bytes, `printf` with its floating conversions under 8128, strtod under 8064, `sscanf` under 2496 and
scanf's floating conversions under 1088 more, the stream core under
1136 bytes, the allocator under 768, `time.h` under 9856 and its `strftime` under 3392, the multibyte and wide characters under 4992 and
their `mbrtowc` under 384, the wide input and output under 7808 and `wcsftime` under 3392, POSIX.1-2024's functions that need
no system under 18368, of which the memory streams under 2048, `inet_pton` and `inet_ntop` under 1792,
the 48-bit generator under 960, `getdelim` under 320, `libgen.h` under 320, `search.h` under 1152, `fnmatch`
under 1152, `getopt` under 512 and `strptime` under 3072, and `regex.h` apart from them under 20096, and
the functions over the stubs (§ Descriptors) apart from them under 768, and the clocks and sleeps
(§ Clocks and sleeping) apart from them under 2432, and POSIX.1-2024's text and message headers
(§ Text and messages) under 5696; of the transcendental functions' C, exp under 2752, sin under
7680, pow under 11008, and the double ones together under 73728; of the float functions' own C
(§ The float forms), expf under 2304, sinf under 3328, powf under 6272, and every float member of
`math.h` together under 45952. Each budget is the measurement below with about a tenth more, room for
a fix.

Measured, as bytes of `.text` with the peephole pass (`cc.md` § The peephole pass), and in brackets
without it, `b8cc -O0` (the test `lib_function_sizes_and_the_budgets` holds `string.h` under its
1324, `printf` — `printf`, `vfprintf` and `__format`, the C of its own a program calling `printf`
links — under its 2176, `printf` with floating conversions — those, `__yalibc_format_float`,
`__yalibc_unpack`, `__yalibc_halve12` and `__yalibc_quadruple` — under its 8128, strtod — `strtod`,
`__yalibc_strtod`, `__yalibc_pack` and the four `__yalibc_big_` loops — under its 8064, `sscanf` — `sscanf`,
`vsscanf` and `__yalibc_scan` — under its 2496, `__yalibc_scan_float` under its 1088, the stream core — the
members every program can reach through `putchar`, `getchar`, `exit` and `abort` — under its 1136, and the
allocator — `malloc`, `free`, `calloc` and `realloc` — under its 768, POSIX's — `libc_posix_sources`,
101 members besides `regex.h`'s — under its 18368, the memory streams — `__yalibc_mem_open`, `fmemopen` and `open_memstream` —
under 2048, `inet_pton` and `inet_ntop` under 1792, the 48-bit generator — `__yalibc_rand48` and the ten
functions over it — under 960, `getdelim` under 320, `libgen.h`'s two under 320, `search.h`'s eleven under
1152, `fnmatch` under 1152, `getopt` under 512 and `strptime` under 3072, `regex.h`'s six — `regcomp`,
`regexec`, `regerror`, `regfree` and the two matchers — under 20096, the ten functions over the stubs
— `read`, `write`, `close`, `lseek`, `isatty`, `unlink`, `open`, `creat`, `fileno` and `fdopen` —
under 768, the eight of the clocks and sleeps — `__yalibc_clock`, `clock_gettime`, `clock_getres`,
`__yalibc_wait_until`, `clock_nanosleep`, `nanosleep`, `timespec_get` and `sleep` — under 2432, the four
of the file status — `__yalibc_fstat`, `fstat`, `stat` and `lstat` — under 576, and the
transcendental budgets
below their table; `lib_the_peephole_pass_shrinks_the_library` holds every member to no more than its size without the
pass). The tables are measured from code written with the instruction set's second revision (the
operations on D, `PUSH M`, `LEA`, `EXT X`, `INC`/`DEC [SP+o]`; `cc.md` § Code generation), the
hand-written members using them too. A program writing one `int` with `printf` links 1816 bytes of
yalibc's `.text` (3737 at a 32-bit `int`; `stdio_what_writing_an_int_costs`):

| `string.h` | bytes | `ctype.h` | bytes | `stdlib.h`, `inttypes.h` | bytes |
| --- | --- | --- | --- | --- | --- |
| `memcpy` | 44 (59) | `isalpha` | 34 (37) | `abs` | 11 (16) |
| `memmove` | 95 (124) | `isdigit` | 20 (23) | `labs` | 44 (46) |
| `memset` | 32 (46) | `isalnum` | 48 (51) | `ldiv` | 77 (79) |
| `memcmp` | 67 (88) | `isspace` | 27 (30) | `atoi` | 126 (150) |
| `strlen` | 23 (41) | `isupper` | 20 (23) | `atol` | 184 (201) |
| `strcpy` | 32 (46) | `islower` | 20 (23) | `__yalibc_strto` | 562 (608) |
| `strncpy` | 65 (98) | `isxdigit` | 48 (51) | `strtol` | 133 (143) |
| `strcat` | 44 (66) | `ispunct` | 62 (65) | `strtoul` | 84 (90) |
| `strcmp` | 60 (80) | `toupper` | 23 (26) | `llabs`, `imaxabs` | 77 (82) each |
| `strncmp` | 72 (97) | `tolower` | 23 (26) | `lldiv`, `imaxdiv` | 109 (115) each |
| `strchr` | 43 (56) | `isblank` | 20 (23) | `atoll` | 306 (326) |
| `strrchr` | 48 (60) | `iscntrl` | 24 (29) | `__yalibc_strtoll` | 767 (820) |
| `strstr` | 70 (98) | `isgraph` | 20 (23) | `strtoll` | 244 (257) |
| `strerror` | 44 (63) | `isprint` | 20 (23) | `strtoull` | 172 (180) |
| `memchr` | 43 (59) | | | `strtoimax`, `strtoumax` | 43 (45) each |
| `strncat` | 61 (95) | | | `rand` | 39 (44) |
| `strspn` | 65 (97) | | | `srand` | 6 (6) |
| `strcspn` | 64 (90) | | | `qsort` | 255 (343) |
| `strpbrk` | 52 (76) | | | `bsearch` | 80 (98) |
| `strtok` | 76 (106) | | | `exit` | 87 (110) |
| `strcoll` | 10 (12) | | | `abort` | 12 (12) |
| `strxfrm` | 40 (59) | | | `malloc` | 398 (471) |
| | | | | `free` | 21 (28) |
| | | | | `calloc` | 71 (80) |
| | | | | `realloc` | 118 (129) |
| | | | | `div` | 43 (47) |
| | | | | `atexit` | 74 (91) |
| | | | | `_Exit`, `getenv`, `system` | 7 (7), 116 (151), 10 (14) |
| **total** | **1150 (1616)** | **total** | **409 (453)** | **total** | **4484 (5008)** |

| `stdio.h`: streams | bytes | `stdio.h`: formatting | bytes | `stdio.h`: the rest | bytes |
| --- | --- | --- | --- | --- | --- |
| `__yalibc_files` | 0 (0) | `__format` | 1675 (1917) | `fopen` | 339 (389) |
| `__yalibc_flush` | 116 (147) | `printf` | 26 (32) | `fclose` | 75 (98) |
| `__yalibc_put` | 233 (267) | `vprintf` | 15 (17) | `fflush` | 70 (86) |
| `__yalibc_in` | 90 (115) | `fprintf` | 24 (30) | `setvbuf` | 128 (147) |
| `__yalibc_get` | 265 (333) | `vfprintf` | 115 (139) | `setbuf` | 26 (27) |
| `fputc` | 37 (43) | `sprintf` | 24 (30) | `fgets` | 84 (112) |
| `fgetc` | 33 (37) | `vsprintf` | 46 (54) | `fputs` | 36 (42) |
| `putchar` | 12 (14) | `snprintf` | 26 (32) | `puts` | 38 (41) |
| `getchar` | 9 (11) | `vsnprintf` | 57 (64) | `fread` | 36 (41) |
| `putc` | 10 (12) | `__yalibc_scan` | 2014 (2270) | `fwrite` | 36 (41) |
| `getc` | 7 (9) | `scanf` | 26 (32) | `ungetc` | 63 (82) |
| | | `vscanf` | 15 (17) | `feof`, `ferror` | 9 (15) each |
| | | `fscanf` | 24 (30) | `clearerr` | 18 (23) |
| | | `vfscanf` | 28 (30) | `remove`, `rename` | 7 (9), 10 (12) |
| | | `sscanf` | 24 (30) | `perror` | 69 (78) |
| | | `vsscanf` | 31 (33) | `fseek` | 180 (201) |
| | | | | `ftell` | 245 (279) |
| | | | | `rewind` | 34 (39) |
| | | | | `fgetpos`, `fsetpos` | 61 (74), 19 (22) |
| | | | | `gets` | 71 (97) |
| | | | | `freopen` | 112 (134) |
| | | | | `tmpnam`, `__yalibc_tmpname` | 96 (110), 163 (187) |
| | | | | `tmpfile` | 324 (358) |
| **total** | **812 (988)** | **total** | **4172 (4755)** | **total** | **2334 (2731)** |

POSIX.1-2024's functions that need no system (§ POSIX strings and the sections after it), 16682 bytes
(19345) in all, 7512 (8765) in this table, 3114 (3511) in the one after it, 5698 (6645) in the third and 358 (424) in `unistd.h`'s configuration (after `sys/stat.h`'s table); `__yalibc_lseek`, `in6addr_any`,
`in6addr_loopback`, `optarg`, `optind`, `opterr`, `optopt` and `environ` are data alone:

| strings | bytes | `stdlib.h` | bytes | `stdio.h` | bytes | addresses | bytes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `memccpy` | 59 (72) | `setenv` | 167 (198) | `getdelim` | 248 (305) | `__yalibc_bswap16` | 17 (19) |
| `memmem` | 69 (89) | `unsetenv` | 90 (115) | `getline` | 17 (19) | `__yalibc_bswap32` | 164 (170) |
| `stpcpy` | 28 (38) | `rand_r` | 48 (58) | `asprintf` | 24 (30) | `__yalibc_bswap64` | 258 (268) |
| `stpncpy` | 65 (96) | `__yalibc_rand48` | 455 (474) | `vasprintf` | 112 (122) | `htonl`, `ntohl` | 164 (170) each |
| `strnlen` | 29 (48) | `drand48` | 40 (42) | `__yalibc_mem_open` | 1183 (1440) | `htons`, `ntohs` | 17 (19) each |
| `strdup` | 42 (48) | `erand48` | 88 (91) | `fmemopen` | 384 (436) | `inet_pton` | 714 (814) |
| `strndup` | 52 (65) | `lrand48`, `mrand48` | 11 (13) each | `open_memstream` | 211 (235) | `inet_ntop` | 819 (944) |
| `strlcpy` | 57 (70) | `nrand48`, `jrand48` | 28 (30) each | | | `__yalibc_in6_is` | 324 (377) |
| `strlcat` | 34 (50) | `srand48` | 21 (28) | | | | |
| `strtok_r` | 86 (120) | `seed48` | 63 (89) | | | | |
| `strerror_r` | 71 (76) | `lcong48` | 66 (94) | | | | |
| `ffs`, `ffsl`, `ffsll` | 41 (53), 105 (111), 187 (197) | `posix_memalign` | 188 (222) | | | | |
| `strcasecmp` | 62 (79) | `reallocarray` | 45 (49) | | | | |
| `strncasecmp` | 74 (94) | `qsort_r` | 265 (356) | | | | |
| | | C11's `aligned_alloc` | 49 (55) | | | | |
| | | `at_quick_exit`, `quick_exit` | 74 (91), 16 (18) | | | | |
| **total** | **1061 (1306)** | **total** | **1614 (1902)** | **total** | **2179 (2587)** | **total** | **2658 (2970)** |

The rest of `stdlib.h` and `stdio.h` (§ The environment, § Pseudo-random numbers, § POSIX utilities,
§ Stream locks, § Internet addresses), 22 members; `setenv`, above, is 79 (97) bytes smaller for
sharing `__yalibc_env_put`, and `getenv` and `unsetenv` are the size they were:

| the environment | bytes | `random` | bytes | utilities | bytes | `stdio.h`, addresses | bytes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `environ` | 0 (0) | `__yalibc_random` | 745 (840) | `a64l` | 352 (362) | `flockfile`, `funlockfile` | 1 (3) each |
| `__yalibc_env_put` | 303 (346) | `random` | 4 (6) | `l64a` | 181 (199) | `ftrylockfile` | 2 (6) |
| `__yalibc_env_drop` | 66 (74) | `srandom` | 10 (10) | `getsubopt` | 148 (199) | `getc_unlocked`, `putchar_unlocked` | 7 (9) each |
| `putenv` | 44 (56) | `initstate` | 100 (111) | | | `getchar_unlocked` | 4 (6) |
| `secure_getenv` | 7 (9) | `setstate` | 132 (146) | | | `putc_unlocked` | 10 (12) |
| | | | | | | `inet_addr` | 672 (751) |
| | | | | | | `inet_ntoa` | 318 (354) |
| **total** | **420 (485)** | **total** | **991 (1113)** | **total** | **681 (760)** | **total** | **1022 (1153)** |

| `libgen.h`, `fnmatch.h`, `unistd.h` | bytes | `search.h` | bytes | `time.h` | bytes |
| --- | --- | --- | --- | --- | --- |
| `basename` | 106 (149) | `hcreate` | 44 (50) | `gmtime_r` | 32 (37) |
| `dirname` | 147 (208) | `hsearch` | 188 (212) | `localtime_r` | 10 (12) |
| `fnmatch` | 1038 (1231) | `hdestroy` | 16 (16) | `timegm` | 38 (40) |
| `getopt` | 445 (510) | `lfind` | 49 (63) | `strptime` | 2888 (3240) |
| | | `lsearch` | 64 (78) | | |
| | | `tsearch` | 118 (136) | | |
| | | `tfind` | 61 (80) | | |
| | | `tdelete` | 199 (259) | | |
| | | `twalk` | 137 (167) | | |
| | | `insque` | 75 (90) | | |
| | | `remque` | 43 (67) | | |
| **total** | **1736 (2098)** | **total** | **994 (1218)** | **total** | **2968 (3329)** |

| `regex.h` | bytes |
| --- | --- |
| `regcomp` | 6168 (7463) |
| `regexec` | 847 (1068) |
| `regerror` | 115 (141) |
| `regfree` | 70 (83) |
| `__yalibc_re_vm` (the state machine) | 7315 (8950) |
| `__yalibc_re_bt` (the backtracker) | 3403 (4299) |
| **total** | **17918 (22004)** |

| `unistd.h`, `fcntl.h` | bytes | `stdio.h` | bytes |
| --- | --- | --- | --- |
| `read` | 41 (47) | `fileno` | 21 (34) |
| `write` | 41 (47) | `fdopen` | 354 (395) |
| `close` | 23 (29) | | |
| `lseek` | 51 (61) | | |
| `isatty` | 21 (27) | | |
| `unlink` | 7 (9) | | |
| `open` | 122 (137) | | |
| `creat` | 27 (29) | | |
| **total** | **333 (386)** | **total** | **375 (429)** |

`_exit` is the stub's own 6 bytes. With a 32-bit `int`, `exit` hands it a whole `int`, so a program
links 5 bytes more of `exit` than before the descriptor functions came (§ Descriptors). `open` was 58
(72) and `creat` 15 (17) before they took every flag of `fcntl.h` and the file mode creation mask.

| the rest of the descriptor functions | bytes | | bytes |
| --- | --- | --- | --- |
| `__yalibc_fd_open` | 48 (57) | `fcntl` | 178 (194) |
| `dup` | 19 (21) | `openat` | 78 (90) |
| `dup2` | 41 (50) | `posix_fadvise` | 99 (109) |
| `dup3` | 49 (56) | `posix_fallocate` | 443 (453) |
| `pipe` | 10 (14) | `__yalibc_umask` | 0 (2 bytes of data) |
| `pipe2` | 24 (28) | `umask` | 17 (23) |
| `pread` | 162 (164) | `readv` | 185 (242) |
| `pwrite` | 162 (164) | `writev` | 185 (242) |
| `ftruncate` | 50 (52) | `vdprintf` | 95 (101) |
| `truncate` | 38 (42) | `dprintf` | 24 (30) |
| `fsync` | 7 (9) | `fseeko` | 17 (19) |
| `fdatasync` | 7 (9) | `ftello` | 9 (11) |
| `sync` | 1 (1) | | |
| `posix_close` | 24 (27) | | |
| `lockf` | 50 (59) | | |
| **total** | **692 (753)** | **total** | **1330 (1514)** |

2022 (2267) in all, under a budget of 2240 of their own, outside POSIX's 13824.

| the clocks and sleeps | bytes | | bytes |
| --- | --- | --- | --- |
| `__yalibc_clock` | 495 (519) | `clock_nanosleep` | 541 (563) |
| `clock_gettime` | 28 (36) | `nanosleep` | 35 (43) |
| `clock_getres` | 201 (219) | `timespec_get` | 162 (173) |
| `__yalibc_wait_until` | 731 (752) | `sleep` | 77 (79) |
| **total** | **1455 (1526)** | **total** | **815 (858)** |

Most of it is 64-bit arithmetic on `time_t` and the cycle count; the divisions themselves are the
runtime's helpers. A program calling `time` and `clock` links none of them (§ Clocks and sleeping).

| `sys/stat.h` | bytes |
| --- | --- |
| `__yalibc_fstat` | 357 |
| `fstat` | 40 |
| `stat` | 74 |
| `lstat` | 10 |
| **total** | **481 (511 without the peephole pass)** |

`__yalibc_fstat` links `memset`. A program calling `isatty`, `lseek` and `close` links none of the four
(§ File status).

| `unistd.h`'s configuration | bytes |
| --- | --- |
| `sysconf` | 41 (48) |
| `__yalibc_pathconf` | 35 (42) |
| `pathconf` | 75 (79) |
| `fpathconf` | 75 (79) |
| `confstr` | 132 (176) |
| **total** | **358 (424)** |

`pathconf` links `stat` and `fpathconf` `fstat` (§ File status), both `__yalibc_pathconf`; `sysconf`
is its table alone (§ Configuration).

| the path functions (§ Paths) | bytes |
| --- | --- |
| `__yalibc_atpath` and the 37 functions, `access` to `mkdtemp` | 1510 (1722 without the peephole pass) |

Budgeted apart from the rest of POSIX's, within 1664. Each of the 27 that fail is a store to `errno`
and a return; `realpath`, `mkostemp`, `access` and `__yalibc_atpath` are most of the rest. A program
naming none of them links none.

| `threads.h` | bytes | | bytes | | bytes |
| --- | --- | --- | --- | --- | --- |
| `thrd_create`, `thrd_detach`, `thrd_join` | 4 each | `mtx_init` | 28 | `cnd_init` | 8 |
| `thrd_current` | 6 | `mtx_destroy` | 9 | `cnd_destroy` | 1 |
| `thrd_equal` | 20 | `mtx_lock` | 23 | `cnd_signal`, `cnd_broadcast` | 2 each |
| `thrd_exit` | 16 | `mtx_timedlock` | 59 | `cnd_wait` | 4 |
| `thrd_sleep` | 25 | `mtx_trylock` | 49 | `cnd_timedwait` | 65 |
| `thrd_yield` | 1 | `mtx_unlock` | 29 | `tss_create` (with the destructors' rounds) | 216 |
| `call_once` | 17 | `__yalibc_tss` (the table, `.bss`) | 0 | `tss_delete`, `tss_get`, `tss_set` | 48, 23, 47 |
| **total** | **710 (936 without the peephole pass)** | | | | |

`__yalibc_tss` is 33 bytes of `.bss`, linked by a program that makes a key. `thrd_sleep`,
`mtx_timedlock` and `cnd_timedwait` link `clock_nanosleep` (§ Clocks and sleeping); `thrd_exit` links
`exit`.

| `fenv.h` | bytes | | bytes | | bytes |
| --- | --- | --- | --- | --- | --- |
| `feclearexcept` | 10 | `fetestexcept` | 2 | `feholdexcept` | 8 |
| `fegetexceptflag` | 16 | `fegetround` | 2 | `fesetenv` | 2 |
| `feraiseexcept` | 10 | `fesetround` | 10 | `feupdateenv` | 2 |
| `fesetexceptflag` | 10 | `fegetenv` | 8 | `__yalibc_fe_dfl_env` (`.rodata`) | 0 |
| **total** | **80** | | | | |

`__yalibc_fe_dfl_env` is one byte of `.rodata`, linked by a program naming `FE_DFL_ENV`.

| text and messages | bytes | | bytes | | bytes |
| --- | --- | --- | --- | --- | --- |
| `iconv_open` | 125 (146) | `textdomain` | 48 (56) | `__yalibc_vstrfmon` | 846 (1046) |
| `iconv` | 2435 (2641) | `__yalibc_bind` | 227 (255) | `strfmon` | 26 (32) |
| `iconv_close` | 197 (201) | `bindtextdomain` | 40 (54) | `fmtmsg` | 629 (686) |
| `gettext`, `dgettext`, `dcgettext` | 3 each (5, 7, 9) | `bind_textdomain_codeset` | 15 (17) | `__yalibc_log` (`.data`) | 0 |
| `ngettext`, `dngettext`, `dcngettext` | 28 each (31, 33, 35) | `catopen`, `catgets`, `catclose` | 10, 9, 10 (16, 17, 14) | `openlog`, `closelog`, `setlogmask` | 20, 1, 19 (21, 1, 26) |
| | | | | `syslog` | 393 (481) |
| **total** | **5143 (5830 without the peephole pass)** | | | | |

The 24 members of § Text and messages, under 5696. `strfmon` links `__yalibc_vstrfmon` and through it
the floating conversions; `syslog` links `vsnprintf` and `strerror`.

`tmpfile`'s table of each stream's name is `FOPEN_MAX` shorts of `.bss`, and the hook through which
`fclose` and `exit` remove one two bytes beside `exit`.

| `assert.h` | bytes | `setjmp.h` (assembly) | bytes | `signal.h` | bytes | `locale.h` | bytes |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `__yalibc_assert` | 230 (238) | `setjmp` | 14 | `raise` | 86 (115) | `setlocale` | 52 (61) |
| | | `longjmp` | 17 | `signal` | 66 (87) | `localeconv` | 9 (11) |
| | | | | | | `__yalibc_localeconv` | 43 (56) |
| | | | | **total** | **152 (202)** | **total** | **104 (128)** |

`setlocale` was 40 (56) before it took `LC_MESSAGES` and "POSIX" (it calls `strcmp` now). The locale
objects (§ Locale objects) are 50 members of 690 bytes together (856 without the pass), within a
budget of 768: `nl_langinfo` 133 (165) and ten pointers and its strings in `.rodata`, four bytes of
`.bss` for an abbreviation; `wcsncasecmp_l` 77 (102); `newlocale` 68 (78); `uselocale` 46 (57) and
its pointer; `wcscasecmp_l` 17 (19); `strftime_l` 15 (17); `getlocalename_l` 10 (12); `duplocale`
4 (6); `freelocale` 1; `__yalibc_c_locale` one byte of `.bss`; and each of the others, a call of the
function it is named for, 7 (9) with one argument before the locale and up to 13 (15) with more.
The library's `.text` under `-mdouble=32` passed its 114688 with them (115130), so that budget is
126976.

`signal.h`'s table is 32 bytes of `.bss` beside `raise`; `atexit`'s 64 bytes and a count beside it, and
`exit`'s hook two; `localeconv`'s structure 34 bytes of `.data`.

| `time.h` | bytes | `time.h` | bytes |
| --- | --- | --- | --- |
| `time` | 120 (126) | `__yalibc_tm` | 1716 (1757) |
| `clock` | 115 (119) | `gmtime`, `localtime` | 29 (34), 7 (9) |
| `difftime` | 183 (192) | `asctime`, `ctime` | 646 (802), 23 (31) |
| `mktime` | 1452 (1503) | `strftime` | 2484 (2702) |
| | | `__yalibc_time_names` | 0 (the names in `.rodata`) |
| | | **total** | **6764 (7260)** |

Most of it is 64-bit arithmetic, inline or in the runtime's helpers: a program calling `time` links
120 bytes of it, one calling `gmtime` about 1.7 KB. `gmtime`'s structure is 9 `int`s of `.bss`, and
`asctime`'s array 49 bytes beside a 16-bit `int` (73 beside a 32-bit one), room for any field.
`time.h` is held under 9856 bytes and `strftime` under 3392.

| conversions | bytes | wide strings | bytes | numbers, `wctype.h` | bytes |
| --- | --- | --- | --- | --- | --- |
| `mblen`, `mbtowc`, `wctomb` | 13 (15), 50 (57), 19 (23) | `wcscpy`, `wcsncpy` | 32 (45), 71 (108) | `wcstol`, `wcstoul` | 135 (145), 86 (92) |
| `mbstowcs`, `wcstombs` | 35 (39), 23 (29) | `wmemcpy`, `wmemmove` | 38 (59), 74 (109) | `wcstoll`, `wcstoull` | 246 (259), 174 (182) |
| `btowc`, `wctob`, `mbsinit` | 18 (23), 14 (17), 16 (26) | `wcscat`, `wcsncat` | 46 (64), 67 (90) | `wcstoimax`, `wcstoumax` | 43 (45) each |
| `mbrlen` | 25 (28) | `wcscmp`, `wcsncmp`, `wcscoll` | 56 (72), 65 (88), 10 (12) | `iswalnum` … `iswxdigit` | 22 (25) each |
| `mbrtowc` | 306 (345) | `wcsxfrm`, `wmemcmp` | 31 (44), 72 (101) | `iswctype`, `wctype` | 45 (53), 60 (70) |
| `wcrtomb` | 151 (189) | `wcschr`, `wcsrchr` | 27 (39), 36 (49) | `towlower`, `towupper` | 17 (20) each |
| `mbsrtowcs` | 130 (158) | `wcsspn`, `wcscspn`, `wcspbrk` | 68 (95) each, 24 (34) | `towctrans`, `wctrans` | 35 (39), 44 (48) |
| `wcsrtombs` | 145 (191) | `wcsstr`, `wcstok` | 75 (106), 106 (134) | | |
| | | `wmemchr`, `wcslen`, `wmemset` | 30 (45), 26 (41), 32 (49) | | |
| **total** | **945 (1140)** | **total** | **1054 (1479)** | **total** | **1208 (1317)** |

The multibyte and wide characters come to 3207 bytes (3936), and `wcstod` and `wcstof` to 122 more
(the floating conversions' table), held together with what follows under 4992 and `mbrtowc` under 384. `uchar.h`'s
four (§ Unicode characters) are among them, 260 bytes (306 without the pass): `mbrtoc16` 57,
`c16rtomb` 81, `mbrtoc32` 68 and `c32rtomb` 54, the whole then 3590. POSIX's twelve are 924 more
(1265 without the pass) — `wcpcpy` 28, `wcpncpy` 80, `wcsdup` 41, `wcslcat` 122, `wcslcpy` 84,
`wcsnlen` 31, `wcscasecmp` 68, `wcsncasecmp` 75, `wcwidth` 23, `wcswidth` 58, `mbsnrtowcs` 157 and
`wcsnrtombs` 157 — the whole now 4514, under 4992. Their numeric
conversions share `strtol`'s and `strtod`'s cores, which reading a wide string made 124 bytes larger
each for `__yalibc_strto` and `__yalibc_strtoll` and 226 for `__yalibc_strtod`.

| wide streams | bytes | wide families | bytes | built twice, conversions | bytes |
| --- | --- | --- | --- | --- | --- |
| `__yalibc_wide` | 75 (92) | `fwprintf`, `wprintf`, `swprintf` | 24 (30), 26 (32), 26 (32) | `__yalibc_wformat` | 1609 (1814) |
| `fgetwc`, `getwc`, `getwchar` | 217 (269), 7 (9), 9 (11) | `vfwprintf`, `vwprintf`, `vswprintf` | 59 (65), 15 (17), 70 (78) | `__yalibc_wscan` | 1887 (2123) |
| `fputwc`, `putwc`, `putwchar` | 114 (127), 10 (12), 12 (14) | `fwscanf`, `wscanf`, `swscanf` | 24 (30), 26 (32), 24 (30) | `__yalibc_wscan_float` | 824 (870) |
| `ungetwc` | 110 (133) | `vfwscanf`, `vwscanf`, `vswscanf` | 59 (65), 15 (17), 31 (33) | `__yalibc_format_wide` | 457 (521) |
| `fgetws`, `fputws` | 113 (142), 66 (78) | | | `__yalibc_scan_wide` | 188 (223) |
| `fwide` | 86 (122) | | | | |
| **total** | **819 (1009)** | **total** | **399 (461)** | **total** | **4967 (5549)** |

The wide input and output come to 6185 bytes (7019) and are held under 7808 (the three hooks, each two
bytes of `.rodata`, apart); `wcsftime`, `strftime.c` built wide, is 2466 (2679), held under
`strftime`'s 3392. `__yalibc_wformat`, `__yalibc_wscan` and `__yalibc_wscan_float` are `__format`,
`__yalibc_scan` and `__yalibc_scan_float` built a second time (§ Porting), within a few bytes of them.
A program calling `wprintf("%d")` links 3233 bytes of yalibc's `.text` (7267 with `-mint32`) and one
calling `swscanf("%d")` 3546 (7708), against 2252 and 2626 for `printf` and `sscanf` (4764 and 5147).

| floating conversions | bytes | assembly | bytes |
| --- | --- | --- | --- |
| `__yalibc_format_float` | 3955 (4501) | `__yalibc_halve12` | 113 |
| `__yalibc_unpack` | 383 (396) | `__yalibc_quadruple` | 71 |
| `__yalibc_pack` | 1551 (1618) | `__yalibc_big_mul10` | 66 |
| `__yalibc_strtod` | 4160 (4602) | `__yalibc_big_mul125` | 76 |
| `strtod`, `strtof`, `atof` | 78 (81), 40 (45), 41 (43) | `__yalibc_big_sub` | 61 |
| `__yalibc_fpwork` | 0 (784 bytes of `.bss`) | `__yalibc_big_half` | 21 |
| `__yalibc_scan_float` | 824 (870) | `__yalibc_float_hook` | 0 (2 bytes of `.rodata`) |
| | | `__yalibc_scan_hook` | 0 (2 bytes of `.rodata`) |
| | | `__yalibc_wide_hook`, `__yalibc_scan_wide_hook`, `__yalibc_wscan_hook` | 0 (2 bytes of `.rodata`) each |
| | | each alias (`fabsl`, …) | 3 |
| `wcstod`, `wcstof` | 80 (83), 42 (47) | | |
| **total** | **11152 (12288)** | **total** | **408, and 192 of aliases** |

The assembly loops were 127, 79, 74, 84 and 63 bytes from `__yalibc_halve12` to `__yalibc_big_sub` before
they used the operations on D (`SHL D`, `ADD D`, `CMP D`, `SUB D`, `DEC [SP+o]`).

| `math.h`: cores | bytes | `math.h`: double | bytes | `math.h`: float | bytes |
| --- | --- | --- | --- | --- | --- |
| `__yalibc_integral` | 1203 (1242) | `fabs`, `copysign` | 71 (81), 108 (123) | `fabsf`, `copysignf` | 24 (33), 43 (55) |
| `__yalibc_remainder` | 1508 (1605) | `floor` … `rint` | 47–49 (50–52) each | `floorf` … `rintf` | 15–17 (17–19) each |
| `__yalibc_fma` | 4367 (4560) | `lround`, `lrint` | 153 (161) each | `lroundf`, `lrintf` | 116 (121) each |
| `__yalibc_fpclassify`, `…f` | 199 (208), 167 (171) | `llround`, `llrint` | 173 (181) each | `llroundf`, `llrintf` | 140 (146) each |
| `__yalibc_signbit`, `…f` | 45 (48), 24 (28) | `fmod`, `remainder`, `remquo` | 61 (69), 63 (71), 59 (63) | `fmodf`, `remainderf`, `remquof` | 29 (33), 31 (35), 25 (27) |
| `__yalibc_islessgreater` | 58 (65) | `sqrt` | 1466 (1532) | `sqrtf` | 661 (695) |
| `__yalibc_isunordered` | 58 (65) | `frexp`, `modf` | 424 (436), 302 (317) | `frexpf`, `modff` | 224 (232), 146 (163) |
| `__yalibc_integralf` | 652 (674) | `scalbln`, `scalbn` | 332 (346), 50 (53) | `scalblnf`, `scalbnf` | 190 (199), 18 (20) |
| `__yalibc_remainderf` | 824 (881) | `ilogb`, `logb` | 215 (224), 297 (307) | `ilogbf`, `logbf` | 158 (162), 159 (163) |
| `__yalibc_packf` | 622 (643) | `nan`, `nextafter` | 65 (70), 675 (702) | `nanf`, `nextafterf`, `nexttowardf` | 16 (23), 401 (405), 1015 (1043) |
| `__yalibc_unpackf` | 205 (214) | `fdim`, `fmax`, `fmin` | 343 (361), 252 (273) each | `fdimf`, `fmaxf`, `fminf` | 251 (254), 130 (138) each |
| | | `fma` | 96 (102) | `fmaf` | 1531 (1599) |
| **total** | | | | | **21735 (22793)** |

The double transcendental functions, with the pass (`lib_the_peephole_pass_shrinks_the_library` prints
each without it; together 49351 bytes, so the pass takes some 4.6%), `.text` only — their tables, in
`.rodata`, are `__yalibc_expk`'s 512 bytes, `__yalibc_logk`'s 980, `__yalibc_rem_pio2`'s 146, `__yalibc_atan_k`'s 400
and the polynomials' coefficients, 8 bytes each:

| cores | bytes | double | bytes | long double | bytes |
| --- | --- | --- | --- | --- | --- |
| `__yalibc_mul_dd`, `__yalibc_div_dd` | 475, 527 | `exp`, `exp2`, `expm1` | 462, 701, 683 | each `…l` (aliases) | 3 |
| `__yalibc_poly`, `__yalibc_scale2` | 156, 186 | `log`, `log2`, `log10`, `log1p` | 300, 706, 817, 628 | | |
| `__yalibc_scaled`, `__yalibc_tiny` | 358, 106 | `pow`, `cbrt`, `hypot` | 2372, 1025, 1799 | | |
| `__yalibc_expk`, `__yalibc_logk`, `__yalibc_log_dd` | 848, 1811, 530 | `sin`, `cos`, `tan` | 562, 558, 705 | | |
| `__yalibc_rem_pio2` | 2972 | `asin`, `acos`, `atan`, `atan2` | 936, 1281, 508, 2994 | | |
| `__yalibc_sin_k`, `__yalibc_cos_k` | 323, 610 | `sinh`, `cosh`, `tanh` | 734, 1113, 1260 | | |
| `__yalibc_atan_k`, `__yalibc_asin_k` | 2345, 81 | `asinh`, `acosh`, `atanh` | 762, 685, 1089 | | |
| `__yalibc_sqrt_dd`, `__yalibc_ehalf`, `__yalibc_log_root` | 268, 650, 973 | `erf`, `erfc` | 823, 1447 | | |
| `__yalibc_erf_small`, `__yalibc_erfc_core` | 373, 1172 | `lgamma`, `tgamma` | 1241, 1276 | | |
| `__yalibc_rgam`, `__yalibc_gamma_small` | 1042, 1047 | | | | |
| `__yalibc_lgamma_big`, `__yalibc_sinpi`, `__yalibc_lgamma_neg` | 1058, 618, 1086 | | | | |
| **total** | | | | | **47082 (49351)** |

A program calling `exp` links 2010 bytes of their C (its budget 2752), `sin` 5204 (7680), `pow` 6736
(11008), and every one of them, which no single program can — it would not fit the 64 KB machine —
47082 (73728). Each also links `__yalibc_pack` and `__yalibc_unpack` for its scalings and `sqrt` or `floor`
where it uses them.

The float transcendental functions (§ The float forms), with the pass and without; their tables, in
`.rodata`, are `__yalibc_expf_k`'s 64 bytes, `__yalibc_logf_k`'s 225, `__yalibc_rem_pio2f`'s 25, `__yalibc_atanf_k`'s 40,
`__yalibc_erfcf_k`'s 56, `__yalibc_rgamf`'s 52 and `cbrtf`'s 24, and the polynomials' coefficients, 4 bytes each:

| cores | bytes | functions | bytes |
| --- | --- | --- | --- |
| `__yalibc_scaledf`, `__yalibc_tinyf`, `__yalibc_kindf` | 368 (377), 76 (81), 281 (300) | `expf`, `exp2f`, `expm1f` | 306 (308), 425 (435), 758 (763) |
| `__yalibc_mul_ff`, `__yalibc_div_ff`, `__yalibc_sqrt_ff` | 269 (287), 441 (443), 310 (312) | `logf`, `log2f`, `log10f`, `log1pf` | 208 (210), 322 (324) each, 391 (395) |
| `__yalibc_expf_k`, `__yalibc_logf_k` | 393 (415), 1520 (1571) | `powf`, `cbrtf`, `hypotf` | 1458 (1476), 808 (842), 1227 (1253) |
| `__yalibc_rem_pio2f` | 1333 (1469) | `sinf`, `cosf`, `tanf` | 382 (389), 342 (352), 1195 (1212) |
| `__yalibc_sinf_k`, `__yalibc_cosf_k` | 247 (249), 376 (386) | `asinf`, `acosf`, `atanf`, `atan2f` | 593 (599), 738 (746), 271 (275), 1053 (1079) |
| `__yalibc_atanf_k`, `__yalibc_asinf_k` | 1116 (1134), 185 (187) | `sinhf`, `coshf`, `tanhf` | 404 (408), 191 (195), 863 (873) |
| `__yalibc_ehalff`, `__yalibc_log_rootf` | 416 (425), 649 (655) | `asinhf`, `acoshf`, `atanhf` | 206 (211), 142 (147), 660 (669) |
| `__yalibc_erff_k`, `__yalibc_erfcf_k` | 198 (201), 1259 (1292) | `erff`, `erfcf` | 580 (588), 715 (725) |
| `__yalibc_rgamf`, `__yalibc_gammaf_small` | 487 (508), 744 (766) | `lgammaf`, `tgammaf` | 1706 (1722), 849 (857) |
| `__yalibc_lgammaf_big`, `__yalibc_lgammaf_neg` | 844 (853), 1086 (1099) | | |
| **total** | | | **29713 (30387)** |

A program calling `expf` links 1689 bytes of the float functions' C (its budget 2304) — `expf`,
`__yalibc_expf_k`, `__yalibc_scaledf` and `__yalibc_packf` — `sinf` 2683 (3328), `powf` 4911 (6272), and every
float member of `math.h`, the exact ones of the table above with these, comes to 37984 (45952).
Each also links `sqrtf`, `__yalibc_integralf` or `__yalibc_packf` where it uses them.

The library's C comes to 141937 bytes, 151588 without the pass, and its assembly to 631 more, which
the pass does not touch (`jmp_setjmp_and_longjmp_sizes` holds `setjmp.h`'s). The C but the floating
members comes to 31514 bytes (35983), which the pass shrinks by more than a tenth; the floating
members, nearly all 64-bit arithmetic in helper calls and memory, shrink by under a twentieth
(`lib_the_peephole_pass_shrinks_the_library` holds these four). A program printing a double links
`printf` with its floating conversions, 6245 bytes of the 8128, and `libb8rt`'s 64-bit helpers; one
reading one links strtod, 6011 of its 8064. `stdio.h` comes to 13776 bytes.
Positioning — `fseek`, `ftell`, `rewind`, `fgetpos` and `fsetpos` — is 537 of them (611), linked only
by a program that positions; `ftell` is the largest, its corrections being 32-bit arithmetic on the
position, and `fopen` carries the marking of an appending stream. Positioning is outside the stream
core. `__yalibc_files` is data: the table, 8 slots of 17 bytes in `.data`, and the console buffers, 257
bytes of `.bss`.

**Built with `-mint32`** the library's C comes to 189551 bytes with the pass, against 140788 (the
double transcendental functions change least, being double arithmetic in helper calls: `exp` 482
against 462, `__yalibc_rem_pio2`'s integer loops 4879 against 2972; the float members, with more integer
work, grow more: `expf` 326 against 306, `__yalibc_rem_pio2f` 2271 against 1333): every
`int` local, argument and result is four bytes, held in X:D, and multiplication, division and
variable shifts of an `int` call the 32-bit helpers. `__format` is
3429 bytes (1676), `__yalibc_format_float` 7638 (3861), `__yalibc_strtod` 7381 (4158), `__yalibc_strto` 1107 (562),
`__yalibc_strtoll` 1312 (767), `malloc` 817 (398), `qsort` 607 (255), `fopen` 701 (315), the stream core's
`__yalibc_put` 630 (233); the ctype functions grow most for their size
(`isalpha` 118 against 34), each now comparing a 32-bit argument. No budget holds them
(`int32_library_sizes` prints every member both ways).

The stubs these call are `libb8host.b8a`'s, not counted here (`rt_host_library_member_sizes`):
`_write`, `_read`, `_open` and `_close` are 9 bytes each, sharing `__b8_errno`'s 14-byte tail,
`_lseek` 21 (its answer read back from its arguments, and −1 in X as well on failure, before the
same tail), `_isatty` 20, `_exit` 6 and `_abort` 2.

**The stream core** — `putchar`, `getchar`, `fputc`, `fgetc`, the five `__yalibc_` members, `exit`,
`abort` and `raise` — comes to 978 bytes of its 1136. Every program carries part of it,
since `exit` flushes the streams: a program that only writes links `putchar`, `fputc`, `__yalibc_put`,
`__yalibc_flush` and `exit`, 484 bytes (579) — `exit`'s test of the `atexit` hook is some of them — and
a program that links `abort` (an `assert` does) carries `raise` too: 98 bytes against the 4 `abort`
was when it called `_abort` alone, and the 32-byte table (§ Signals). Reading adds `fgetc`, `__yalibc_in` and `__yalibc_get`, 387
more (483).

**`printf`** comes to 1816 bytes of its 2176, plus the stream core's writing
half; about a hundred of them are `__format`'s reading of `L` and its call of a floating conversion through
`__yalibc_float_hook`, which every program printing anything carries. `vfprintf` is 115 of them: besides setting up the sink it saves, clears and restores the
stream's error indicator so that a failed write answers `EOF`, as C99 asks, and `__format` puts each
full chunk on the stream. The digits are a large part of `__format`: every value is widened to an
`unsigned long long`, so every digit is a call to `__umod64` and one to `__udiv64` with both
operands pushed, and the sign test, the negation and the `va_arg` of an `l` or `ll` argument are
64-bit code of their own; the 64-bit walk and the `ll` and `j` modifiers are a few hundred bytes of it. To stay small, `__format` keeps the sink and the `va_list` of the call in progress in two
static words rather than passing them to each helper — so it is not reentrant, which nothing needs,
since nothing it calls formats again — and reads every argument but an `l`, `ll` or `j` one as one
word through a single helper. A program calling `printf` also links the runtime's 64-bit divide,
which hands a value of 32 bits to the 32-bit one.

**`string.h`** comes to 1204 bytes of its 1324 (1703 without the pass): the memory and string
functions are 1158 and `strerror`, whose messages are `.rodata` and not counted (1830 bytes of them
since the full POSIX errno set, 541 before), 46. `strtok` calls
`strspn` and `strcspn`, and `strcoll` `strcmp`, so a program using them links those too.

`atoi` calls `isspace` and `isdigit`, and `qsort` and `bsearch` call the runtime's multiply (`rand`'s
× 25173 and `atoi`'s × 10 are inline, `cc.md` § Multiplication by a constant),
so a program using them links those members too; `srand` links `rand`'s, which holds the state.
The `long` functions are 32-bit code over the runtime's 32-bit helpers: `atol` calls `__mul32`,
`ldiv` `__div32` and `__mod32`, and `__yalibc_strto` — 554 bytes, the bulk of `strtol` and `strtoul` —
`__udiv32` and `__umod32` once for its overflow bound and `__mul32` per digit, with `isspace`,
`isdigit`, `isalpha`, `isxdigit` and `tolower`. The `long long` functions are the same over the
64-bit helpers: `atoll` calls `__mul64`, `lldiv` and `imaxdiv` `__div64` and `__mod64`, and
`__yalibc_strtoll` — 834 bytes, the bulk of `strtoll`, `strtoull`, `strtoimax` and `strtoumax` —
`__udiv64` and `__umod64` once for its overflow bound and `__mul64` per digit; a program converting
to `long` links none of them.

The allocator comes to 691 bytes of its 768 (804 without the pass), plus the 64-byte `_sbrk` stub.
`malloc`'s 459 hold the
heap walk, the merge and the cut that `realloc` shares, and the two-step move of the break; `calloc`
calls the runtime's divide for its overflow test and `memset`, and `realloc` calls `memcpy`.
