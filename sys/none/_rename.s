; int _rename(const char *old, const char *new) with no files (b8cc --make-sysroot --host none):
; answers -1 with __b8_errno = ENOSYS (docs/abi.md § The none host).

        .global _rename
_rename:
        LD   D, #-38                ; -ENOSYS
        JMP  __b8_result
