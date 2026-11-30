; int _isatty(int fd) with no terminals (b8cc --make-sysroot --host none): answers 0 with
; __b8_errno = ENOSYS -- C's isatty answers 0, not -1 (docs/abi.md § The none host). __b8_result
; stores the error number as wide as the library's errno is, then this answers 0 in its place.

        .global _isatty
_isatty:
        LD   D, #-38                ; -ENOSYS
        CALL __b8_result
        LD   D, #0
        RET
