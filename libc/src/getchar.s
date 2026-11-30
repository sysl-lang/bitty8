; int getchar(void): the next input byte, or -1 at the end of input, through TRAP service 2
; (docs/abi.md § System calls, docs/libc.md § I/O).

        .global getchar
getchar:  TRAP
          .byte 2            ; D = the byte, or -1
          RET
