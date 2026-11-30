; int _read(int fd, void *buf, unsigned n): up to n bytes from fd into buf, through TRAP service 2,
; read; answers the count (0 at the end of the file), or -1 with __b8_errno set (docs/abi.md § Stubs).
; The block is the stub's own arguments: fd at [SP+2], buf at [SP+4], n at [SP+6].

        .global _read
_read:  MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 2
        JMP  __b8_result
