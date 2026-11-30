; int _close(int fd) with no files (b8cc --make-sysroot --host none): answers -1 with __b8_errno =
; ENOSYS (docs/abi.md § The none host).

        .global _close
_close: LD   D, #-38                ; -ENOSYS
        JMP  __b8_result
