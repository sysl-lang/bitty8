; unsigned long long _clock(void) with no clock (b8cc --make-sysroot --host none): writes all ones
; into the caller's result space and answers its pointer, with __b8_errno = ENOSYS (docs/abi.md § The
; none host). __b8_result stores the error number as wide as the library's errno is and leaves D -1.

        .global _clock
_clock: LD   D, #-38                ; -ENOSYS
        CALL __b8_result
        LD   X, [SP+2]
        ST   [X+0], D
        ST   [X+2], D
        ST   [X+4], D
        ST   [X+6], D
        MOV  D, X
        RET
