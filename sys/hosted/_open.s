; int _open(const char *path, int flags, int mode): opens path beneath the emulator's root, through
; TRAP service 4, open; answers the new fd, or -1 with __b8_errno set (docs/abi.md § Stubs). The
; block is the stub's own arguments: path at [SP+2], flags at [SP+4], mode at [SP+6].

        .global _open
_open:  MOV  X, SP
        ADD  X, #2
        TRAP
        .byte 4
        JMP  __b8_result
