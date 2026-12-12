/* The system stubs, the functions a target supplies for the C library to reach its system through
   (docs/abi.md § Stubs): libb8host.b8a is the emulator's set. A failing stub answers -1 with errno
   set (errno.h), except _isatty, which answers 0. */
#ifndef _SYS_B8STUBS_H
#define _SYS_B8STUBS_H

/* The flags of _open: an access mode, then any of the rest. fcntl.h defines each with the same
   spelling, so the two headers can be included together. */
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0x0004
#define O_TRUNC 0x0008
#define O_APPEND 0x0010
#define O_EXCL 0x0020

/* A stub takes and answers words, whatever int is: int and unsigned int where int is 16 bits, short
   and unsigned short where it is 32 (-mint32), so the same stubs serve both libraries. b8cc
   --make-sysroot writes in the pair for its sysroot's int (docs/libc.md § Configuration). */
#include <b8config.h>

typedef @INT16_TYPE@ __b8_word;
typedef @UINT16_TYPE@ __b8_uword;

__b8_word _read(__b8_word fd, void *buf, __b8_uword n);
__b8_word _write(__b8_word fd, const void *buf, __b8_uword n);
__b8_word _open(const char *path, __b8_word flags, __b8_word mode);
__b8_word _close(__b8_word fd);
long _lseek(__b8_word fd, long offset, __b8_word whence);
__b8_word _isatty(__b8_word fd);
__b8_word _unlink(const char *path);
__b8_word _rename(const char *old, const char *new);
/* The calendar time in seconds since 1970-01-01 00:00:00 UTC, and the cycles since reset; each -1
   (all ones) with errno set where the target has no such clock. */
long long _time(void);
unsigned long long _clock(void);
/* _exit takes an int at either width, as POSIX's unistd.h declares it, so the two headers agree: an
   int travels low word first (docs/abi.md § The 32-bit int), so the stub reads its low word, the
   16-bit status the exit service ends the program with, at the same place either way. Neither
   _exit nor _abort returns, which a program read as C11 or later is told. */
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Noreturn
#endif
void _exit(int status);
#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Noreturn
#endif
void _abort(void);
void *_sbrk(__b8_word incr);

#endif
