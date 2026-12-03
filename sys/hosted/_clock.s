; unsigned long long _clock(void): the cycles the machine has run since reset, through TRAP service
; 11, clock (docs/abi.md § Stubs). The block is the caller's result space: the hidden pointer at
; [SP+2] goes to the service as X, which writes the eight bytes there, and D answers the pointer as a
; long long result is answered. The service does not fail.

        .global _clock
_clock: LD   X, [SP+2]
        TRAP
        .byte 11
        MOV  D, X
        RET
