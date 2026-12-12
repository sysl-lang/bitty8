/* What yalibc's portable core takes from the Bitty8 port (libc/README.md § Porting, docs/libc.md
   § Porting): the system stubs _read, _write, _open, _close, _lseek, _isatty, _unlink, _rename, _time,
   _clock, _exit, _abort and _sbrk with the O_* flags of _open (sys/b8stubs.h, libb8host.b8a's set),
   the rate _clock counts at, and the sizes of the library's buffers, the sysroot's stream_buffer and
   sink_buffer (b8config.h, written by b8cc --make-sysroot). The core includes this header and no
   other of the port's. */
#ifndef __YALIBC_PORT_H
#define __YALIBC_PORT_H

#include <b8config.h>
#include <sys/b8stubs.h>

/* The types the stubs take and answer for a descriptor, a count or a status, and for a count of
   bytes. */
#define __YALIBC_SYS_INT __b8_word
#define __YALIBC_SYS_UINT __b8_uword

/* The bytes of stdin's and stdout's static buffers and of a buffer fopen takes from malloc. */
#define __YALIBC_CONFIG_STREAM_BUFFER __B8_CONFIG_STREAM_BUFFER

/* The bytes printf and fprintf gather before putting them on the stream. */
#define __YALIBC_CONFIG_SINK_BUFFER __B8_CONFIG_SINK_BUFFER

/* The cycles _clock counts in a second: Bitty8's nominal clock, one cycle per instruction
   (docs/bitty8.md §5, Timing). */
#define __YALIBC_CYCLES_PER_SECOND 300000

#endif
