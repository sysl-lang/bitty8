; int _isatty(int fd): 1 when fd is a terminal, through TRAP service 7, isatty. Otherwise 0, with
; __b8_errno set (ENOTTY, or EBADF for an fd that is not open) -- C's isatty answers 0, not -1
; (docs/abi.md § Stubs). The block is the stub's own argument, fd at [SP+2].

        .global _isatty
_isatty:
        MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 7
        CMP  A, #0
        JN   .fail
        RET
.fail:  NEG  B                  ; errno is below 128: -D is -B with A cleared
        LD   A, #0
        ST   [__b8_errno], D
        LD   D, #0
        RET
