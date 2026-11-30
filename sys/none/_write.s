; int _write(int fd, const void *buf, unsigned n) with no system to write to (b8cc --make-sysroot
; --host none): answers -1 with __b8_errno = ENOSYS (docs/abi.md § The none host).

        .global _write
_write: LD   D, #-38                ; -ENOSYS
        JMP  __b8_result
