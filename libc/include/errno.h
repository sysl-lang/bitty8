/* Errors (C99 §7.5, docs/libc.md § Errors). errno is the word a failing system stub stores its error
   number in, and the numbers are Bitty8's own, the table of docs/abi.md § System calls. */
#ifndef _ERRNO_H
#define _ERRNO_H

extern int __b8_errno;

#define errno __b8_errno

#define EPERM 1
#define ENOENT 2
#define EIO 5
#define EBADF 9
#define ENOMEM 12
#define EACCES 13
#define EEXIST 17
#define ENOTDIR 20
#define EISDIR 21
#define EINVAL 22
#define EMFILE 24
#define ENOTTY 25
#define ENOSPC 28
#define ESPIPE 29
#define EDOM 33
#define ERANGE 34
#define ENAMETOOLONG 36
#define ENOSYS 38
#define ENOTEMPTY 39
#define EILSEQ 84

#endif
