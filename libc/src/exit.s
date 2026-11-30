; void exit(int status): ends the program with status through TRAP service 0, which does not
; return (docs/abi.md § System calls, docs/libc.md § I/O).

        .global exit
exit:     LD   D, [SP+2]     ; void exit(int status)
          TRAP
          .byte 0            ; does not return
