; long _lseek(int fd, long offset, int whence) with no files (b8cc --make-sysroot --host none):
; answers -1L, low word in D and high word in X, with __b8_errno = ENOSYS (docs/abi.md § The none
; host).

        .global _lseek
_lseek: LD   X, #-1                 ; the high word of -1; __b8_result leaves X alone
        LD   D, #-38                ; -ENOSYS
        JMP  __b8_result
