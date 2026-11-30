; void _exit(int status): ends the program with status through TRAP service 0, exit, which does not
; return (docs/abi.md § Stubs). The block is the stub's own argument, status at [SP+2].

        .global _exit
_exit:  MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 0
