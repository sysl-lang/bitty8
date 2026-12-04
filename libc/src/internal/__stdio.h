/* What the stream functions and the printf and scanf families share, inside the C library
   (docs/libc.md § Streams, § printf subset, § Formatted input). */
#ifndef __MICA_STDIO_INTERNAL_H
#define __MICA_STDIO_INTERNAL_H

#include <stdio.h>
#include <wchar.h>
#include "__port.h"

/* The bytes of the library's own stream buffers, the sysroot's stream_buffer (docs/libc.md
   § Buffering, § Configuration). */
#define __MICA_BUF __MICA_CONFIG_STREAM_BUFFER

/* A stream's flags. R and W are what it was opened for; IN says its buffer holds input; EOF and ERR
   are its indicators; LBF and NBF its buffering, full when neither; PROBE that stdout's buffering is
   decided by _isatty at its first write; BACK that ungetc's byte waits; HEAP that the buffer came
   from malloc; APP that its fd appends, so its waiting output lands at the end (ftell); TMP that its
   file is tmpfile's, removed when it is closed. BYTE and WIDE are its orientation (C99 §7.19.2p4),
   neither until its first byte or wide operation: __mica_put and __mica_in refuse a WIDE stream and
   set BYTE, and a wide operation refuses a BYTE stream (__mica_wide). On a WIDE stream BACK says that
   ungetwc's wide character waits in state.__wc. */
#define __MICA_R 1u
#define __MICA_W 2u
#define __MICA_IN 4u
#define __MICA_EOF 8u
#define __MICA_ERR 16u
#define __MICA_LBF 32u
#define __MICA_NBF 64u
#define __MICA_PROBE 128u
#define __MICA_BACK 256u
#define __MICA_HEAP 512u
#define __MICA_APP 1024u
#define __MICA_TMP 2048u
#define __MICA_BYTE 4096u
#define __MICA_WIDE 8192u

/* Begins a wide operation on f (docs/libc.md § Streams): answers EOF, setting the error indicator and
   EBADF, when f is byte-oriented; else 0, with f's conversion state made initial when f was not yet
   wide-oriented and WIDE cleared, so that __mica_put, __mica_get and __mica_in serve the operation.
   __MICA_WIDE_END(f) ends it, f wide-oriented. */
int __mica_wide(FILE *f);
#define __MICA_WIDE_END(f) ((f)->flags = ((f)->flags & ~__MICA_BYTE) | __MICA_WIDE)

/* Removes the file of f, a __MICA_TMP stream whose fd is closed, for fclose and exit; set by the first
   tmpfile (exit.c holds it, tmpfile.c sets it). */
extern void (*__mica_close_hook)(FILE *f);

/* The name of temporary file n, below TMP_MAX, written at s (L_tmpnam bytes); answers s. */
char *__mica_tmpname(char *s, unsigned n);

/* Writes the output waiting in f's buffer to its fd, again after a short count; answers 0, or EOF
   with the error indicator set and the waiting bytes dropped when a write fails. Nothing while f is
   reading. */
int __mica_flush(FILE *f);

/* Puts the n bytes at p on f, flushing as its buffering says; answers how many it took, fewer than n
   when f is not open for writing (EBADF) or a write fails. */
size_t __mica_put(FILE *f, const char *p, size_t n);

/* Turns f to reading, flushing its output first; answers 0, or EOF when f is not open for reading
   (EBADF, the error indicator set) or the flush fails. */
int __mica_in(FILE *f);

/* Reads up to n bytes of f into p, ungetc's byte first; answers how many, fewer than n at the end of
   the file (the end-of-file indicator set) or on a failed read (the error indicator set). */
size_t __mica_get(FILE *f, char *p, size_t n);

/* The bytes of a stream sink's buffer, the sysroot's sink_buffer: printf and fprintf hand their
   output to the stream in chunks of this many. */
#define __SINK_BUFFER __MICA_CONFIG_SINK_BUFFER

/* Where formatted bytes go. Each byte is stored at `at` while `room` lasts; a stream sink (one with a
   `file`) then puts the full buffer, the __SINK_BUFFER bytes before `at`, on the stream and starts it
   again, and any other sink drops the byte. `count` counts every byte, stored or dropped. */
struct __sink {
    char *at;
    size_t room;
    FILE *file;
    int count;
};

/* Formats `format` with the arguments at `ap` into `s`; answers s->count. */
int __format(struct __sink *s, const char *format, __mica_va_list ap);

/* A conversion's flags, each the bit of its place in "-0+ #": - 0 + space #. */
#define __MICA_LEFT 1u
#define __MICA_ZERO 2u
#define __MICA_PLUS 4u
#define __MICA_SPACE 8u
#define __MICA_ALT 16u

/* Writes n bytes from p, p moving on by step after each (n copies of *p when step is 0); nothing when
   n is not positive. */
typedef void __mica_put_n(const char *p, int n, int step);

/* A conversion __format reaches through a hook, the floating formatter or the writer of wide
   characters: c with the flags, the field width (not negative), the precision (negative when there is
   none), the arguments at *ap and what `mode` says, written through put_n; answers 0, or INT_MIN for an
   encoding error, which __format ORs into its count so that the count is negative. */
typedef int __mica_conv(int c, unsigned flags, int width, int prec, __mica_va_list *ap, int mode, __mica_put_n *put_n);

/* Writes the floating conversion c (one of a A e E f F g G) of the next argument at *ap — a long
   double when mode is 1, else a double — through put_n (docs/libc.md § Floating conversions);
   answers 0. */
__mica_conv __mica_format_float;

/* __mica_format_float's address, or a null pointer when the port's member of this name holds it
   through a weak import and the program links no unit importing the formatter, so __format never
   pulls the formatter in (docs/libc.md § Porting; __mica_float_hook.c is the portable definition). */
extern __mica_conv *const __mica_float_hook;

/* What the scanf family reads (docs/libc.md § Formatted input): the stream `file`, or when it is null
   the string at `s`, whose NUL is its end of file; `left`, the characters the directive being executed
   may still read; and `count`, the characters read so far, which %n stores. */
struct __mica_scan {
    FILE *file;
    const unsigned char *s;
    size_t left;
    int count;
};

/* Executes `format` over `in`, storing through the pointers at ap; answers the input items assigned,
   or EOF for an input failure before the first conversion (__mica_scan.c). */
int __mica_scan(struct __mica_scan *in, const char *format, __mica_va_list ap);

/* The next character of `in` as an unsigned char, or EOF at its end, on a failed read or when `left`
   is 0; and c pushed back to be read again, nothing for EOF. */
int __mica_scan_get(struct __mica_scan *in);
void __mica_scan_unget(struct __mica_scan *in, int c);

/* Reads a floating input item from `in`, its first character there and not white space, and stores
   it at p, unless p is null, as a float when mod is 0 and as a double (long double) for l (L);
   answers 1, or 0 when the item read is not a matching sequence (docs/libc.md § Formatted input). */
int __mica_scan_float(struct __mica_scan *in, int mod, void *p);

/* __mica_scan_float's address, or a null pointer when the port's member of this name holds it through
   a weak import and the program links no unit importing it (__mica_scan_hook.c is the portable
   definition). */
extern int (*const __mica_scan_hook)(struct __mica_scan *, int, void *);

/* Writes the conversion c, 'c' or 's', of the next argument at *ap where it is or makes wide
   characters (docs/libc.md § Formatted output) — %lc and %ls of the printf family, every c and s of
   the wprintf family: from an int or a multibyte string when `mode` has bit 0 (no l), else from a
   wint_t or a wide string, and into wide characters when it has bit 1 (__mica_wformat), else into
   bytes; through put_n, which takes a wide character at p for a step of 2. An encoding error sets
   errno EILSEQ and writes nothing more of the conversion. */
__mica_conv __mica_format_wide;

/* __mica_format_wide's address, or a null pointer when the port's member of this name holds it
   through a weak import and the program links no unit importing it, so __format never pulls it in
   and writes %lc and %ls as they stand (__mica_wide_hook.c is the portable definition). */
extern __mica_conv *const __mica_wide_hook;

/* Stores c, a character a %c, %s or %[ conversion read, as `mode` says (docs/libc.md § Formatted
   input): with bit 1 clear c is a byte, gathered with those before it into a multibyte character
   (mbrtowc) that is stored as a wide character at the element (wchar_t *)p + *k — %lc, %ls and %l[
   of the scanf family; with bit 1 set c is a wide character, stored as itself there with bit 0 (the
   l modifier) and else as its multibyte character at the bytes p + *k (wcrtomb) — the wscanf
   family's. *k moves past what was stored; nothing is stored where p is null. c of EOF ends the
   conversion. Answers 0, or -1 with errno EILSEQ for an encoding error, a multibyte character left
   incomplete at the end among them. */
typedef int __mica_scan_conv(int c, char *p, size_t *k, int mode);
__mica_scan_conv __mica_scan_wide;

/* __mica_scan_wide's address, or a null pointer when the port's member of this name holds it through
   a weak import and the program links no unit importing it, so that %lc, %ls and %l[ are matching
   failures (__mica_scan_wide_hook.c is the portable definition). */
extern __mica_scan_conv *const __mica_scan_wide_hook;

/* The wide formatted functions' cores are __format.c, __mica_scan.c and __mica_scan_float.c compiled
   a second time with __MICA_WIDE_BUILD defined (docs/libc.md § Porting): the same text over wchar_t
   in place of char, into members of their own, so a program of the narrow functions links what it
   would without them. Their sink and input, and their names: */

/* Where the wprintf family's wide characters go: put on the stream `file` with fputwc when there is
   one, else stored at `at` while `room` lasts and dropped after. `count` counts every character,
   stored or dropped, and is made negative by an encoding error or a failed fputwc. */
struct __mica_wsink {
    wchar_t *at;
    size_t room;
    FILE *file;
    int count;
};

/* Formats the wide `format` with the arguments at `ap` into `s`; answers s->count. */
int __mica_wformat(struct __mica_wsink *s, const wchar_t *format, __mica_va_list ap);

/* What the wscanf family reads, as struct __mica_scan: the wide stream `file` through fgetwc, or the
   wide string at `s`. */
struct __mica_wscan {
    FILE *file;
    const wchar_t *s;
    size_t left;
    int count;
};

int __mica_wscan(struct __mica_wscan *in, const wchar_t *format, __mica_va_list ap);

/* The next wide character of `in` — an int, so one from U+8000 up is negative where int is 16 bits,
   and U+FFFF, which is WEOF, is EOF — or EOF at its end, on a failed read or an encoding error, or when
   `left` is 0; and c pushed back to be read again, nothing for EOF. */
int __mica_wscan_get(struct __mica_wscan *in);
void __mica_wscan_unget(struct __mica_wscan *in, int c);

int __mica_wscan_float(struct __mica_wscan *in, int mod, void *p);
extern int (*const __mica_wscan_hook)(struct __mica_wscan *, int, void *);

/* The names a source built twice uses for what differs between its builds: the character of a format
   and its unsigned value, the sink or the input and the functions over them. */
#ifdef __MICA_WIDE_BUILD
#define __MICA_CHAR wchar_t
#define __MICA_UCHAR wchar_t
#define __MICA_SINK struct __mica_wsink
#define __MICA_FORMAT __mica_wformat
#define __MICA_SCAN struct __mica_wscan
#define __MICA_SCAN_CORE __mica_wscan
#define __MICA_SCAN_GET __mica_wscan_get
#define __MICA_SCAN_UNGET __mica_wscan_unget
#define __MICA_SCAN_FLOAT __mica_wscan_float
#define __MICA_SCAN_HOOK __mica_wscan_hook
#else
#define __MICA_CHAR char
#define __MICA_UCHAR unsigned char
#define __MICA_SINK struct __sink
#define __MICA_FORMAT __format
#define __MICA_SCAN struct __mica_scan
#define __MICA_SCAN_CORE __mica_scan
#define __MICA_SCAN_GET __mica_scan_get
#define __MICA_SCAN_UNGET __mica_scan_unget
#define __MICA_SCAN_FLOAT __mica_scan_float
#define __MICA_SCAN_HOOK __mica_scan_hook
#endif

#endif
