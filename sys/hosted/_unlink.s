; int _unlink(const char *path): removes the name path through TRAP service 8, unlink; answers 0, or
; -1 with __b8_errno set (docs/abi.md § Stubs). The block is the stub's own argument, path at [SP+2].

        .global _unlink
_unlink:
        MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 8
        JMP  __b8_result
