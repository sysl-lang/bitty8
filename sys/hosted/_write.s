; int _write(int fd, const void *buf, unsigned n): up to n bytes from buf to fd, through TRAP
; service 3, write; answers the count, or -1 with __b8_errno set (docs/abi.md § Stubs). The block is
; the stub's own arguments: fd at [SP+2], buf at [SP+4], n at [SP+6].

        .global _write
_write: MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 3
        JMP  __b8_result
