; int _read(int fd, void *buf, unsigned n) with no system to read from (b8cc --make-sysroot --host
; none): answers -1 with __b8_errno = ENOSYS (docs/abi.md § The none host).

        .global _read
_read:  LD   D, #-38                ; -ENOSYS
        JMP  __b8_result
