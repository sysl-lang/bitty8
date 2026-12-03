; long long _time(void): the calendar time, seconds since 1970-01-01 00:00:00 UTC, through TRAP service
; 10, time (docs/abi.md § Stubs). The block is the caller's result space: the hidden pointer at
; [SP+2] goes to the service as X, which writes the eight bytes there, and D answers the pointer as a
; long long result is answered. The service does not fail.

        .global _time
_time:  LD   X, [SP+2]
        TRAP
        .byte 10
        MOV  D, X
        RET
