/* __b8_files: the table of streams (docs/libc.md § Buffering). stdin and stdout have static buffers
   of __B8_BUF bytes and stderr is unbuffered; stdout's buffering is decided at its first write. The
   other slots are free until fopen takes one. */
#include "__stdio.h"

static unsigned char in_buf[__B8_BUF];
static unsigned char out_buf[__B8_BUF];
static unsigned char err_buf[1];

FILE __b8_files[FOPEN_MAX] = {
    { in_buf, __B8_BUF, 0, 0, 0, __B8_R },
    { out_buf, __B8_BUF, 0, 0, 1, __B8_W | __B8_PROBE },
    { err_buf, 1, 0, 0, 2, __B8_W | __B8_NBF },
};
