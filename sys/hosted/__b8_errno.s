; __b8_errno, the word a failing system stub stores its error number in, and __b8_result, the tail
; every stub answering "a count or -1" jumps to with the service's D (docs/abi.md § Stubs).
;
; A D of 0 or more is the stub's answer as it is. A negative D is -errno: errno is stored in
; __b8_errno and the stub answers -1. Every errno is below 128, so -D is -B with A cleared.

        .global __b8_errno, __b8_result

__b8_result:
        CMP  A, #0
        JN   .fail
        RET
.fail:  NEG  B
        LD   A, #0
        ST   [__b8_errno], D
        LD   D, #-1
        RET

        .bss
__b8_errno:
        .space 2
