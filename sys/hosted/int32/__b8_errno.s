; __b8_errno and __b8_result for a C library built for a 32-bit int (b8cc -mint32): sys/hosted's own,
; with __b8_errno four bytes wide, as errno is an int, and a failing stub's error number stored with
; its high word cleared (docs/abi.md § The 32-bit int). The stubs answer words either way.

        .global __b8_errno, __b8_result

__b8_result:
        CMP  A, #0
        JN   .fail
        RET
.fail:  NEG  B
        LD   A, #0
        ST   [__b8_errno], D
        LD   B, #0
        ST   [__b8_errno+2], D
        LD   D, #-1
        RET

        .bss
__b8_errno:
        .space 4
