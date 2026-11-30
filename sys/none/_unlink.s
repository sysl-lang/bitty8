; int _unlink(const char *path) with no files (b8cc --make-sysroot --host none): answers -1 with
; __b8_errno = ENOSYS (docs/abi.md § The none host).

        .global _unlink
_unlink:
        LD   D, #-38                ; -ENOSYS
        JMP  __b8_result
