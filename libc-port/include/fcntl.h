/* POSIX.1-2024's fcntl.h (docs/libc.md § Descriptors): open and creat over the _open stub, every
   constant and type the page names, and the permission bits of a file's mode. The O_ flags the _open
   stub honours are spelled as sys/b8stubs.h spells them, so the two headers can be included together;
   the rest take bits above them, each its own. */
#ifndef _FCNTL_H
#define _FCNTL_H

/* A file's mode, the permission bits open and creat give a file they create. */
#ifndef __YALIBC_MODE_T
#define __YALIBC_MODE_T
typedef unsigned int mode_t;
#endif

/* A file offset, as unistd.h has it. */
#ifndef __YALIBC_OFF_T
#define __YALIBC_OFF_T
typedef long off_t;
#endif

/* A process id, as sys/types.h has it. */
#ifndef __YALIBC_PID_T
#define __YALIBC_PID_T
typedef int pid_t;
#endif

/* The access modes, O_ACCMODE their mask: O_EXEC and O_SEARCH share the fourth value, as POSIX
   allows. Then the flags open may add to one. */
#define O_RDONLY 0
#define O_WRONLY 1
#define O_RDWR 2
#define O_EXEC 3
#define O_SEARCH 3
#define O_ACCMODE 3
#define O_CREAT 0x0004
#define O_TRUNC 0x0008
#define O_APPEND 0x0010
#define O_EXCL 0x0020
#define O_CLOEXEC 0x0040
#define O_CLOFORK 0x0080
#define O_DIRECTORY 0x0100
#define O_NOCTTY 0x0200
#define O_NOFOLLOW 0x0400
#define O_NONBLOCK 0x0800
#define O_SYNC 0x1000
#define O_DSYNC 0x2000
#define O_RSYNC 0x4000
#define O_TTY_INIT 0

/* fcntl's commands. */
#define F_DUPFD 0
#define F_GETFD 1
#define F_SETFD 2
#define F_GETFL 3
#define F_SETFL 4
#define F_GETLK 5
#define F_SETLK 6
#define F_SETLKW 7
#define F_SETOWN 8
#define F_GETOWN 9
#define F_DUPFD_CLOEXEC 10
#define F_DUPFD_CLOFORK 11
#define F_OFD_GETLK 12
#define F_OFD_SETLK 13
#define F_OFD_SETLKW 14
#define F_GETOWN_EX 15
#define F_SETOWN_EX 16

/* A descriptor's flags, F_GETFD's and F_SETFD's. */
#define FD_CLOEXEC 1
#define FD_CLOFORK 2

/* A lock's type, struct flock's l_type. */
#define F_RDLCK 0
#define F_WRLCK 1
#define F_UNLCK 2

/* Whom a descriptor's signals go to, struct f_owner_ex's type. */
#define F_OWNER_PID 1
#define F_OWNER_PGRP 2

/* The *at functions: the descriptor that stands for the current directory, and their flags. */
#define AT_FDCWD (-100)
#define AT_EACCESS 1
#define AT_SYMLINK_NOFOLLOW 2
#define AT_SYMLINK_FOLLOW 4
#define AT_REMOVEDIR 8

/* posix_fadvise's advice, Linux's values. */
#define POSIX_FADV_NORMAL 0
#define POSIX_FADV_RANDOM 1
#define POSIX_FADV_SEQUENTIAL 2
#define POSIX_FADV_WILLNEED 3
#define POSIX_FADV_DONTNEED 4
#define POSIX_FADV_NOREUSE 5

/* A record lock: its type, where l_start counts from (a SEEK_ value), its first byte and length (0:
   to the end, however far it grows), and the process holding it. */
struct flock {
    short l_type;
    short l_whence;
    off_t l_start;
    off_t l_len;
    pid_t l_pid;
};

/* A descriptor's owner, F_GETOWN_EX's and F_SETOWN_EX's: a process or a process group. */
struct f_owner_ex {
    int type;
    pid_t pid;
};

/* lseek's whence, as stdio.h and unistd.h have them. */
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* The permission bits of a mode: read, write and search for the owner, the group and others, as
   sys/stat.h has them. The open service gives a file it creates these (mode & 0777), narrowed by the
   host's umask; it gives no file the set-ID and sticky bits after them. */
#define S_IRWXU 0700
#define S_IRUSR 0400
#define S_IWUSR 0200
#define S_IXUSR 0100
#define S_IRWXG 070
#define S_IRGRP 040
#define S_IWGRP 020
#define S_IXGRP 010
#define S_IRWXO 07
#define S_IROTH 04
#define S_IWOTH 02
#define S_IXOTH 01
#define S_ISUID 04000
#define S_ISGID 02000
#define S_ISVTX 01000

int open(const char *path, int oflag, ...);
int creat(const char *path, mode_t mode);

#endif
