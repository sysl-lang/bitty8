; int _close(int fd): closes fd through TRAP service 5, close; answers 0, or -1 with __b8_errno set
; (docs/abi.md § Stubs). The block is the stub's own argument, fd at [SP+2].

        .global _close
_close: MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 5
        JMP  __b8_result
