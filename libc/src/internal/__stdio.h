/* What the stream functions and the printf family share, inside the C library (docs/libc.md
   § Streams, § printf subset). */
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
   from malloc; APP that its fd appends, so its waiting output lands at the end (ftell). */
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

#endif
