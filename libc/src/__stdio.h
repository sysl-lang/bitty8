/* What the printf family shares, inside the C library (docs/libc.md § printf subset). */
#ifndef __B8_STDIO_INTERNAL_H
#define __B8_STDIO_INTERNAL_H

#include <stdio.h>

/* The bytes of a console sink's buffer: printf and vprintf write in chunks of this many. */
#define __SINK_BUFFER 32

/* Where formatted bytes go. Each byte is stored at `at` while `room` lasts; a console sink (one with a
   `start`) then writes the buffer from `start` to fd 1 with __write and starts it again, and any
   other sink drops the byte. `count` counts every byte, stored or dropped. */
struct __sink {
    char *at;
    size_t room;
    char *start;
    int count;
};

/* Formats `format` with the arguments at `ap` into `s`; answers s->count. */
int __format(struct __sink *s, const char *format, __b8_va_list ap);

/* Writes the n bytes at buf to fd 1 through the _write stub; answers 0, or EOF when a write fails. */
int __write(const char *buf, size_t n);

#endif
