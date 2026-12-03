/* What the stream functions and the printf and scanf families share, inside the C library
   (docs/libc.md § Streams, § printf subset, § Formatted input). */
#ifndef __MICA_STDIO_INTERNAL_H
#define __MICA_STDIO_INTERNAL_H

#include <stdio.h>
#include "__port.h"

/* The bytes of the library's own stream buffers, the sysroot's stream_buffer (docs/libc.md
   § Buffering, § Configuration). */
#define __MICA_BUF __MICA_CONFIG_STREAM_BUFFER

/* A stream's flags. R and W are what it was opened for; IN says its buffer holds input; EOF and ERR
   are its indicators; LBF and NBF its buffering, full when neither; PROBE that stdout's buffering is
   decided by _isatty at its first write; BACK that ungetc's byte waits; HEAP that the buffer came
   from malloc; APP that its fd appends, so its waiting output lands at the end (ftell); TMP that its
   file is tmpfile's, removed when it is closed. */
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

/* Writes the floating conversion c (one of a A e E f F g G) of the next argument at *ap — a long
   double when ldbl, else a double — with the flags, the field width (not negative) and the precision
   (negative when there is none), through put_n (docs/libc.md § Floating conversions). */
void __mica_format_float(int c, unsigned flags, int width, int prec, __mica_va_list *ap, int ldbl, __mica_put_n *put_n);

/* __mica_format_float's address, or a null pointer when the port's member of this name holds it
   through a weak import and the program links no unit importing the formatter, so __format never
   pulls the formatter in (docs/libc.md § Porting; __mica_float_hook.c is the portable definition). */
extern void (*const __mica_float_hook)(int, unsigned, int, int, __mica_va_list *, int, __mica_put_n *);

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

#endif
