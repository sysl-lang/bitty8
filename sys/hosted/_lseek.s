; long _lseek(int fd, long offset, int whence): moves fd's position to offset from the start, the
; position or the end, through TRAP service 6, lseek; answers the new position, or -1 with __b8_errno
; set (docs/abi.md § Stubs). The block is the stub's own arguments: fd at [SP+2], offset at
; [SP+4..7], whence at [SP+8]. The service writes the new position over the offset, where the stub
; reads it back: low word into D, high word into X, as a long is answered.

        .global _lseek
_lseek: MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 6
        CMP  A, #0
        JN   .fail
        LD   D, [SP+4]
        LD   X, [SP+6]
        RET
.fail:  LD   X, #-1                 ; the high word of -1; __b8_result leaves X alone
        JMP  __b8_result
