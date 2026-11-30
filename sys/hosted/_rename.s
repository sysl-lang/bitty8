; int _rename(const char *old, const char *new): moves the name old to new through TRAP service 9,
; rename; answers 0, or -1 with __b8_errno set (docs/abi.md § Stubs). The block is the stub's own
; arguments: old at [SP+2], new at [SP+4].

        .global _rename
_rename:
        MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 9
        JMP  __b8_result
