/* The system stubs, the functions a target supplies for the C library to reach its system through
   (docs/abi.md § Stubs): libb8host.b8a is the emulator's set. A failing stub answers -1 with errno
   set (errno.h), except _isatty, which answers 0. */
#ifndef _SYS_B8STUBS_H
#define _SYS_B8STUBS_H

/* The flags of _open: an access mode, then any of the rest. */
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_CREAT 0x0004
#define O_TRUNC 0x0008
#define O_APPEND 0x0010
#define O_EXCL 0x0020

int _read(int fd, void *buf, unsigned n);
int _write(int fd, const void *buf, unsigned n);
int _open(const char *path, int flags, int mode);
int _close(int fd);
long _lseek(int fd, long offset, int whence);
int _isatty(int fd);
int _unlink(const char *path);
int _rename(const char *old, const char *new);
void _exit(int status);
void _abort(void);
void *_sbrk(int incr);

#endif
